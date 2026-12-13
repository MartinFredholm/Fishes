#include "simulation.h"
#include "raymath.h"

Grid::Grid(World world, float cell_size)
    : cell_size(cell_size), gx((int)(world.width / cell_size) + 1),
      gy((int)(world.height / cell_size) + 1), cell_start(gx * gy + 1),
      fill(gx * gy) {}

void Grid::build(const std::vector<Fish> &fish) {
    std::fill(cell_start.begin(), cell_start.end(), 0);
    fish_by_cell.resize(fish.size());
    for (const Fish &f : fish)
        cell_start[cy(f.kin.pos.y) * gx + cx(f.kin.pos.x) + 1]++;
    for (int c = 0; c < gx * gy; ++c)
        cell_start[c + 1] += cell_start[c];
    std::copy(cell_start.begin(), cell_start.end() - 1, fill.begin());
    for (int i = 0; i < (int)fish.size(); ++i) {
        const Vector2 &p = fish[i].kin.pos;
        fish_by_cell[fill[cy(p.y) * gx + cx(p.x)]++] = i;
    }
}

Target sharkGetTarget(int i, const std::vector<Shark> &sharks,
                      const std::vector<Fish> &fish, const Grid &grid,
                      const HuntingParams &params) {
    const Kinematics &self = sharks[i].kin;
    int closest = -1;
    float closest_distance = params.sight_range;
    Vector2 closest_relative_pos = {0.0f, 0.0f};
    grid.forFishInCellsAround(self.pos, params.sight_range, [&](int f) {
        if (fish[f].dead) {
            return;
        }
        const Kinematics &candidate = fish[f].kin;
        Vector2 candidate_relative_pos = candidate.pos - self.pos;
        float distance = Vector2Length(candidate_relative_pos);
        if (distance < closest_distance && distance < params.sight_range) {
            closest = f;
            closest_distance = distance;
            closest_relative_pos = candidate_relative_pos;
        }
    });
    return {closest, closest_relative_pos, closest_distance};
}

Hunger sharkUpdateHunger(const Shark &shark, const HuntingParams &params,
                         float dt) {
    Hunger hunger;
    hunger.time = shark.hunger.time + dt;
    hunger.value = shark.hunger.value;
    if (hunger.time > params.eat_duration) {
        hunger.value = Clamp(hunger.value + params.hunger_rate * dt, 0, 1);
    }
    return hunger;
}

std::vector<Vector2> killFish(std::vector<Shark> &sharks,
                              std::vector<Fish> &fish,
                              const HuntingParams &params) {
    std::vector<Vector2> killed;
    for (Shark &s : sharks) {
        if (s.target.index < 0) {
            continue;
        }
        Fish &target = fish[s.target.index];
        if ((s.target.distance < params.eat_distance) &&
            (std::abs(Vector2Angle(s.kin.heading, s.target.relative_pos)) <
             params.eat_heading_angle) &&
            (s.hunger.time > params.eat_duration)) {
            target.dead = true;
            killed.push_back(target.kin.pos);
            s.hunger.value = 0.0;
            s.hunger.time = 0.0;
        }
    }
    return killed;
}

Commands getCommands(const Vector2 &a_des_world, const Kinematics &kin,
                     const MotionParams &params) {
    Vector2 v_des = kin.v * kin.heading + a_des_world * params.tau;

    float phi_des = std::atan2(-v_des.y, v_des.x);
    float e_phi = Wrap(phi_des - kin.phi, -PI, PI);

    float r_cmd = Clamp(params.K_phi * e_phi, -params.r_max, params.r_max);
    float v_cmd =
        Clamp(std::hypot(v_des.x, v_des.y), params.v_min, params.v_max);
    return {v_cmd, r_cmd};
}

namespace {

float circleClearance(Vector2 c, float R, float wall_clearance, World world) {
    return std::min({c.x - R, world.width - c.x - R, c.y - R,
                     world.height - c.y - R}) -
           wall_clearance;
}

Vector2 nearWallNormal(Vector2 p, float clearance, float wall_buffer_dist,
                       World world) {
    float buffer = wall_buffer_dist + clearance;
    Vector2 n{0, 0};
    if (p.x < buffer)
        n.x += 1;
    if (p.x > world.width - buffer)
        n.x -= 1;
    if (p.y < buffer)
        n.y += 1;
    if (p.y > world.height - buffer)
        n.y -= 1;
    return n;
}

} // namespace

Commands safetyFilter(Commands cmd, const Kinematics &kin,
                      const MotionParams &motion, const SafetyParams &safety,
                      World world) {
    Vector2 fwd = kin.heading;
    Vector2 left = {fwd.y, -fwd.x};
    float R = kin.v / motion.r_max;
    float margin = kin.v * motion.T_r + safety.safety_margin;

    float clearPos = circleClearance(kin.pos + left * R, R,
                                     motion.wall_clearance, world);
    float clearNeg = circleClearance(kin.pos - left * R, R,
                                     motion.wall_clearance, world);

    Vector2 n = nearWallNormal(kin.pos, motion.wall_clearance,
                               safety.wall_buffer_dist, world);
    bool heading_out = Vector2DotProduct(fwd, n) > 0.0f;
    if (heading_out || std::max(clearPos, clearNeg) >= margin)
        return cmd;
    float turn;
    if (std::abs(clearPos - clearNeg) < CLEARANCE_TIE)
        turn = (kin.r >= 0.0f) ? 1.0f : -1.0f;
    else
        turn = (clearPos > clearNeg) ? 1.0f : -1.0f;

    return {std::min(cmd.v_cmd, motion.v_cruise), turn * motion.r_max};
}

namespace {

float wallRamp(float d, float buffer) {
    return Clamp(1.0f - d / buffer, 0.0f, 1.0f);
}

Vector2 fadeTowardWalls(Vector2 a, Vector2 pos, float clearance,
                        float wall_buffer_dist, World world) {
    float toward_x_wall =
        (a.x < 0) ? wallRamp(pos.x - clearance, wall_buffer_dist)
                  : wallRamp(world.width - pos.x - clearance, wall_buffer_dist);
    float toward_y_wall =
        (a.y < 0)
            ? wallRamp(pos.y - clearance, wall_buffer_dist)
            : wallRamp(world.height - pos.y - clearance, wall_buffer_dist);
    return {a.x * (1.0f - toward_x_wall), a.y * (1.0f - toward_y_wall)};
}

Vector2 escapeDirection(Vector2 away, float distance, Vector2 fish_pos,
                        const Kinematics &shark,
                        const FishSteeringParams &params) {
    float ahead_of_shark =
        std::max(Vector2DotProduct(away, shark.heading), 0.0f);
    float closeness =
        Clamp(1.0f - distance / params.escape_range, 0.0f, 1.0f);
    Vector2 shark_left = {shark.heading.y, -shark.heading.x};
    float side = Vector2DotProduct(fish_pos - shark.pos, shark_left) >= 0.0f
                     ? 1.0f
                     : -1.0f;
    Vector2 break_direction =
        shark.heading * std::cos(params.break_angle) +
        shark_left * (side * std::sin(params.break_angle));
    return Vector2Normalize(
        Vector2Lerp(away, break_direction, ahead_of_shark * closeness));
}

} // namespace

Vector2 unweightedWallRepulsion(Vector2 pos, float wall_clearance,
                                float wall_buffer_dist, World world) {
    return {wallRamp(pos.x - wall_clearance, wall_buffer_dist) -
                wallRamp(world.width - pos.x - wall_clearance,
                         wall_buffer_dist),
            wallRamp(pos.y - wall_clearance, wall_buffer_dist) -
                wallRamp(world.height - pos.y - wall_clearance,
                         wall_buffer_dist)};
}

Vector2 desiredFishAcceleration(int i, const std::vector<Shark> &sharks,
                                const std::vector<Fish> &fish,
                                const MotionParams &motion, const Grid &grid,
                                const FishSteeringParams &params, World world) {

    const Kinematics &self = fish[i].kin;

    Vector2 a_sep{}, a_coh{}, a_align{}, a_flee{}, sum_pos{}, sum_vel{};

    int adj_fish = 0;
    grid.forFishInCellsAround(self.pos, params.sight_range, [&](int j) {
        if ((j == i) || fish[j].dead) {
            return;
        }
        const Kinematics &other = fish[j].kin;
        Vector2 relative_pos = other.pos - self.pos;
        float distance = Vector2Length(relative_pos);
        if (distance > (params.sight_range)) {
            return;
        }
        if (distance < (params.comfort_range) && distance > 1e-6f) {

            a_sep -= relative_pos * (1.0f - distance / params.comfort_range) /
                     distance;
        }
        adj_fish++;
        sum_pos += relative_pos;
        sum_vel += other.heading * other.v;
    });

    if (adj_fish > 0) {
        a_coh = sum_pos / adj_fish;
        a_align = (sum_vel / adj_fish) - self.heading * self.v;
    }

    Vector2 a_walls = unweightedWallRepulsion(
        self.pos, motion.wall_clearance, params.wall_buffer_dist, world);

    Vector2 a_cruise = self.heading * (motion.v_cruise - self.v);

    for (const Shark &s : sharks) {
        Vector2 relative_pos =
            nearestPointOnBodyLine(self.pos, s.body.body_line) - self.pos;
        float distance = Vector2Length(relative_pos);
        if (distance > (params.flee_range) || distance < 1e-6f) {
            continue;
        }
        Vector2 away = relative_pos / -distance;
        a_flee += escapeDirection(away, distance, self.pos, s.kin, params) *
                  (1.0f - distance / params.flee_range);
    }

    Vector2 a_des =
        params.w_walls * a_walls + params.w_align * a_align +
        a_cruise / params.T_cruise + params.w_coherence * a_coh +
        params.w_separation * a_sep +
        params.w_flee *
            Vector2Normalize(fadeTowardWalls(a_flee, self.pos,
                                             motion.wall_clearance,
                                             params.wall_buffer_dist, world));
    return a_des;
}

namespace {

float awayFromWallFade(float heading_away, float fade_angle) {
    float fade_end = std::sin(fade_angle);
    if (heading_away <= 0.0f)
        return 1.0f;
    if (heading_away >= fade_end)
        return 0.0f;
    return 1.0f - heading_away / fade_end;
}

} // namespace

Vector2 headingFadedWallRepulsion(const Kinematics &kin, float wall_clearance,
                                  float wall_buffer_dist, float fade_angle,
                                  World world) {
    Vector2 push = unweightedWallRepulsion(kin.pos, wall_clearance,
                                           wall_buffer_dist, world);
    float away_x = (push.x < 0.0f) ? -kin.heading.x : kin.heading.x;
    float away_y = (push.y < 0.0f) ? -kin.heading.y : kin.heading.y;
    return {push.x * awayFromWallFade(away_x, fade_angle),
            push.y * awayFromWallFade(away_y, fade_angle)};
}

std::vector<OtherShark> otherSharks(int i, const std::vector<Shark> &sharks) {
    std::vector<OtherShark> others;
    others.reserve(sharks.size() - 1);
    for (int j = 0; j < (int)sharks.size(); ++j)
        if (j != i)
            others.push_back({sharks[j].kin, sharks[j].body.body_line});
    return others;
}

Vector2 desiredSharkAcceleration(int i, const std::vector<Shark> &sharks,
                                 const MotionParams &motion,
                                 const SharkSteeringParams &params,
                                 World world) {

    const Shark &self = sharks[i];
    Vector2 a_sep{}, a_chase{};

    for (int j = 0; j < (int)sharks.size(); j++) {
        if (j == i) {
            continue;
        }
        Vector2 relative_pos =
            nearestPointOnBodyLine(self.kin.pos, sharks[j].body.body_line) -
            self.kin.pos;
        float distance = Vector2Length(relative_pos);
        if (distance < (params.comfort_range) && distance > 1e-6f) {

            a_sep -= relative_pos * (1.0f - distance / params.comfort_range) /
                     distance;
        }
    }

    Vector2 a_walls = headingFadedWallRepulsion(
        self.kin, motion.wall_clearance, params.wall_buffer_dist,
        params.wall_fade_angle, world);

    Vector2 a_cruise = self.kin.heading * (motion.v_cruise - self.kin.v);

    if (self.target.index >= 0 && self.target.distance > 1e-6f) {
        a_chase = self.target.relative_pos *
                  (1.0f - self.target.distance / params.sight_range) /
                  self.target.distance;
    }
    Vector2 a_des = params.w_walls * a_walls + a_cruise / params.T_cruise +
                    params.w_separation * a_sep +
                    params.w_chase * self.hunger.value * a_chase;
    return a_des;
}

static Vector2 offsetInside(Vector2 pos, float clearance, World world) {
    Vector2 inside = {
        std::clamp(pos.x, clearance, world.width - clearance),
        std::clamp(pos.y, clearance, world.height - clearance)};
    return inside - pos;
}

static void translateShark(Shark &shark, Vector2 offset) {
    shark.kin.pos += offset;
    for (PathPoint &p : shark.body.path)
        p.pos += offset;
    for (Vector2 &p : shark.body.spine)
        p += offset;
    for (Vector2 &p : shark.body.body_line)
        p += offset;
}

void keepInside(World world, std::vector<Fish> &fish,
                std::vector<Shark> &sharks, const MotionParams &fish_motion,
                const MotionParams &shark_motion) {
    for (Fish &f : fish)
        f.kin.pos += offsetInside(f.kin.pos, fish_motion.wall_clearance, world);
    for (Shark &s : sharks)
        translateShark(
            s, offsetInside(s.kin.pos, shark_motion.wall_clearance, world));
}
