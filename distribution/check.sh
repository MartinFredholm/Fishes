#!/bin/bash
set -u

if (($# < 4)); then
    echo "usage: check.sh <distribution build dir> <version> <source dir> <arch>..." >&2
    exit 2
fi

dist_dir=$1
version=$2
source_dir=$3
shift 3
archs=("$@")

app=$dist_dir/Fishes.app
zip=$dist_dir/Fishes-$version.zip
executable=$app/Contents/MacOS/Fishes
plist=$app/Contents/Info.plist
unzip_dir=$dist_dir/check-unzipped

minimum_macos=11.0
bundle_identifier=io.github.martinfredholm.fishes
expected_bundle_files=(
    Contents/Info.plist
    Contents/MacOS/Fishes
    Contents/Resources/Fishes.icns
    Contents/_CodeSignature/CodeResources
)
linked_archives=(libraylib.a libomp.a)
expected_architectures="arm64 x86_64"
native_cpu_flags='-mcpu=native|-march=native'

failures=0

check() {
    local name=$1
    shift
    local output
    if output=$("$@" 2>&1); then
        printf 'pass  %s\n' "$name"
    else
        printf 'FAIL  %s\n' "$name"
        [ -n "$output" ] && printf '%s\n' "$output" | head -20 | sed 's/^/      /'
        failures=$((failures + 1))
    fi
}

version_at_most() {
    local IFS=.
    local a=($1) b=($2) i
    for i in 0 1 2; do
        ((${a[i]:-0} < ${b[i]:-0})) && return 0
        ((${a[i]:-0} > ${b[i]:-0})) && return 1
    done
    return 0
}

minimum_macos_per_object() {
    local file=$1 arch=$2 commands
    commands=$(otool -arch "$arch" -l "$file") || return 1
    [ -n "$commands" ] || return 1
    awk '
        /^[^ ].*:$/ {
            object = $0
            sub(/:$/, "", object)
            if (!(object in seen)) { seen[object] = 1; order[++count] = object }
            next
        }
        $1 == "cmd" && ($2 == "LC_BUILD_VERSION" || $2 == "LC_VERSION_MIN_MACOSX") {
            want = 1
            next
        }
        want && ($1 == "minos" || $1 == "version") { minimum[object] = $2; want = 0 }
        END {
            for (i = 1; i <= count; i++)
                print order[i], (order[i] in minimum ? minimum[order[i]] : "none")
        }' <<<"$commands"
}

minimums_satisfy() {
    local file=$1 arch=$2 relation=$3 lines line declared bad=0
    lines=$(minimum_macos_per_object "$file" "$arch") || {
        echo "no $arch slice in $file"
        return 1
    }
    while read -r line; do
        declared=${line##* }
        case $relation in
        equal) [ "$declared" = "$minimum_macos" ] ;;
        at-most) [ "$declared" != none ] && version_at_most "$declared" "$minimum_macos" ;;
        esac || {
            echo "$line"
            bad=1
        }
    done <<<"$lines"
    return $bad
}

expected_cpu_flag() {
    case $1 in
    arm64) echo -mcpu=apple-m1 ;;
    x86_64) echo -march=ivybridge ;;
    *) return 1 ;;
    esac
}

executable_has_expected_architectures() {
    local actual
    actual=$(lipo -archs "$executable") || return 1
    actual=$(tr ' ' '\n' <<<"$actual" | sort | xargs)
    [ "$actual" = "$expected_architectures" ] || {
        echo "architectures: $actual, expected: $expected_architectures"
        return 1
    }
}

compiles_without_native_cpu_flags() {
    local arch commands bad=0
    for arch in "${archs[@]}"; do
        commands=$dist_dir/$arch/compile_commands.json
        [ -f "$commands" ] || {
            echo "no $commands"
            bad=1
            continue
        }
        if grep -E -- "$native_cpu_flags" "$commands"; then
            bad=1
        fi
    done
    return $bad
}

compiles_with_architecture_cpu_flag() {
    local arch commands expected cpu_flags bad=0
    for arch in "${archs[@]}"; do
        commands=$dist_dir/$arch/compile_commands.json
        expected=$(expected_cpu_flag "$arch") || {
            echo "no expected CPU flag for $arch"
            bad=1
            continue
        }
        cpu_flags=$(grep -oE -- '-m(cpu|arch)=[^ "]+' "$commands" | sort -u)
        [ "$cpu_flags" = "$expected" ] || {
            echo "$arch compiles with: $(xargs <<<"$cpu_flags"), expected: $expected"
            bad=1
        }
    done
    return $bad
}

executable_minimum_is_floor() {
    local arch bad=0
    for arch in "${archs[@]}"; do
        minimums_satisfy "$executable" "$arch" equal || bad=1
    done
    return $bad
}

archives_minimum_within_floor() {
    local arch archive bad=0
    for arch in "${archs[@]}"; do
        for archive in "${linked_archives[@]}"; do
            minimums_satisfy "$dist_dir/deps/$arch/lib/$archive" "$arch" at-most || bad=1
        done
    done
    return $bad
}

links_only_system_libraries() {
    local arch dependencies bad=0
    for arch in "${archs[@]}"; do
        dependencies=$(otool -arch "$arch" -L "$executable") || return 1
        if tail -n +2 <<<"$dependencies" | awk '{print $1}' |
            grep -vE '^(/usr/lib/|/System/Library/)'; then
            bad=1
        fi
        if otool -arch "$arch" -l "$executable" | grep -E '/opt/homebrew|/usr/local'; then
            bad=1
        fi
    done
    return $bad
}

plist_value_is() {
    local key=$1 expected=$2 actual
    actual=$(plutil -extract "$key" raw -o - "$plist") || {
        echo "$key is missing"
        return 1
    }
    [ "$actual" = "$expected" ] || {
        echo "$key is '$actual', expected '$expected'"
        return 1
    }
}

bundle_holds_only() {
    local actual expected
    [ -d "$app" ] || {
        echo "no $app"
        return 1
    }
    actual=$(cd "$app" && find . -mindepth 1 ! -type d | sed 's|^\./||' | sort)
    expected=$(printf '%s\n' "${expected_bundle_files[@]}" | sort)
    diff <(echo "$expected") <(echo "$actual")
}

signed_ad_hoc() {
    local bundle=$1
    codesign --verify --deep --strict "$bundle" || return 1
    codesign --display --verbose "$bundle" 2>&1 | grep -qx 'Signature=adhoc' || {
        echo "not an ad-hoc signature"
        return 1
    }
}

zip_holds_only_app() {
    local top_level
    top_level=$(unzip -Z1 "$zip" | cut -d/ -f1 | sort -u) || return 1
    [ "$top_level" = Fishes.app ] || {
        echo "top level: $top_level"
        return 1
    }
}

unzipped_app_signed_ad_hoc() {
    rm -rf "$unzip_dir"
    ditto -x -k "$zip" "$unzip_dir" || return 1
    signed_ad_hoc "$unzip_dir/Fishes.app"
}

version_is_semantic() {
    [[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || {
        echo "'$version' is not X.Y.Z"
        return 1
    }
}

head_tags_match_version() {
    local tags tag bad=0
    tags=$(git -C "$source_dir" tag --points-at HEAD) || return 1
    for tag in $tags; do
        if [[ $tag =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]] && [ "$tag" != "v$version" ]; then
            echo "HEAD is tagged $tag, the project version is $version"
            bad=1
        fi
    done
    return $bad
}

check "R1  executable holds exactly $expected_architectures" executable_has_expected_architectures
check "R2  executable declares minimum macOS $minimum_macos" executable_minimum_is_floor
check "R2  raylib and libomp objects declare minimum macOS <= $minimum_macos" archives_minimum_within_floor
check "R3  executable links only /usr/lib and /System/Library" links_only_system_libraries
check "R4  no compile command uses $native_cpu_flags" compiles_without_native_cpu_flags
check "R4  each architecture compiles with its CPU baseline" compiles_with_architecture_cpu_flag
check "R8  CFBundleName" plist_value_is CFBundleName Fishes
check "R8  CFBundleDisplayName" plist_value_is CFBundleDisplayName Fishes
check "R8  CFBundleIdentifier" plist_value_is CFBundleIdentifier "$bundle_identifier"
check "R8  CFBundleShortVersionString" plist_value_is CFBundleShortVersionString "$version"
check "R8  CFBundleVersion" plist_value_is CFBundleVersion "$version"
check "R8  CFBundleExecutable" plist_value_is CFBundleExecutable Fishes
check "R8  CFBundleIconFile" plist_value_is CFBundleIconFile Fishes.icns
check "R8  LSMinimumSystemVersion" plist_value_is LSMinimumSystemVersion "$minimum_macos"
check "R8  NSHighResolutionCapable" plist_value_is NSHighResolutionCapable true
check "R9  bundle holds only the expected files" bundle_holds_only
check "R10 app has a valid ad-hoc signature" signed_ad_hoc "$app"
check "R12 zip holds Fishes.app at its top level" zip_holds_only_app
check "R12 unzipped app has a valid ad-hoc signature" unzipped_app_signed_ad_hoc
check "R13 version is X.Y.Z" version_is_semantic
check "R13 vX.Y.Z tags on HEAD equal the version" head_tags_match_version

rm -rf "$unzip_dir"
if ((failures > 0)); then
    printf '%d check(s) failed\n' "$failures"
    exit 1
fi
printf 'All checks passed\n'
