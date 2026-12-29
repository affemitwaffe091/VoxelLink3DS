#!/bin/sh
# Run from the repository root. No network except local TLS fixture.
set -eu
mkdir -p build/auth
CXX=${CXX:-c++}
"$CXX" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude source/auth.cpp tests/auth_test.cpp -o build/auth/auth_test
./build/auth/auth_test
"$CXX" -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude \
    source/auth_https.cpp tests/auth_https_test.cpp -o build/auth/auth_https_disabled
./build/auth/auth_https_disabled
"$CXX" -std=c++17 -Wall -Wextra -Werror -pedantic -Iinclude \
    -DVOXELLINK_AUTH_CURL -DVOXELLINK_AUTH_LOCAL_TEST \
    source/auth_https.cpp tests/auth_https_test.cpp \
    $(pkg-config --cflags --libs libcurl) -o build/auth/auth_https_test
python3 tests/run_auth_https_fixture.py ./build/auth/auth_https_test
"$CXX" -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined \
    -fno-sanitize-recover=all -Iinclude source/auth.cpp tests/auth_oauth_wire_test.cpp \
    $(pkg-config --cflags --libs libcurl) -o build/auth/auth_oauth_wire_test
PYTHONDONTWRITEBYTECODE=1 python3 tests/run_auth_oauth_fixture.py ./build/auth/auth_oauth_wire_test
# Optional independent native object build; no sign-in requests or device access.
if [ -n "${DEVKITARM:-}" ] && [ -n "${DEVKITPRO:-}" ]; then
    arm="$DEVKITARM/bin/arm-none-eabi-g++"
    "$arm" -std=gnu++17 -Wall -Wextra -Werror -fno-rtti -fno-exceptions \
        -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
        -Iinclude -D__3DS__ -c source/auth.cpp -o build/auth/auth-arm.o
    "$arm" -std=gnu++17 -Wall -Wextra -Werror -fno-rtti -fno-exceptions \
        -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft \
        -Iinclude -I"$DEVKITPRO/libctru/include" -I"$DEVKITPRO/portlibs/3ds/include" \
        -D__3DS__ -DCURL_STATICLIB -DVOXELLINK_AUTH_CURL \
        -c source/auth_https.cpp -o build/auth/auth-https-arm.o
    file build/auth/auth-arm.o build/auth/auth-https-arm.o
fi
