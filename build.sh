#!/bin/bash
#
# Build the pdp11-aout toolchain and run hello on apout and a 2.11BSD guest.
#
# Usage: build.sh [STAGE...]
#
# With no arguments, runs every stage in ALL_STAGES not yet completed. Named
# stages always run. PDP11_ROOT sets the output directory; the default is this
# directory.
#
# Stages that use real machines run only when named, in this order:
#   sysroot_457 hello_457 run_hardware abi_native abi_link abi_hardware
#   abi_guest torture
# Stage compat needs sysroot_457, and compat_test also uses a real machine.
# Stages kilo, dash, oksh, and overlay_test need compat, and kilo_test, dash_test,
# oksh_test, and overlay_test use a real machine. Stage torture_simh runs the
# torture tests on SIMH instead, using the sysroot_457 files. Stage dash_smoosh
# runs the smoosh shell tests with dash on SIMH. Stages that use a real machine
# need:
#   PDP11_USER        account
#   PDP11_PASSWORD    its password
#   PDP11_HOST        machine for fetching, native compiles, and tests
#   PDP11_HOSTS       machines that run_hardware uses
# Optional:
#   PDP11_REMOTE_DIR  directory in the account's home (default tmp-YYYY-MM-DD)
#   PDP11_457_DIR     directory with the patch level 457 crt0.o, libc.a, libm.a,
#                     and ld, which stage sysroot_457 then uses in place of
#                     PDP11_HOST
#
# Requires: gcc, g++, make, curl, patch, python3, and pdp11 (from the simh
# package).

set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
readonly REPO
readonly ROOT="${PDP11_ROOT:-${REPO}}"
readonly TOOLS="${ROOT}/tools"
readonly TOOLS_PATH="${TOOLS}/bin:${PATH}"
readonly SRC="${ROOT}/src"
readonly BUILD="${ROOT}/build"
readonly DL="${ROOT}/dl"
readonly IMAGES="${ROOT}/images"
readonly SYSROOT="${ROOT}/sysroot"
readonly SYSROOT_457="${ROOT}/sysroot-457"
readonly HARDWARE_HOST="${PDP11_HOST:-}"
readonly HARDWARE_HOSTS="${PDP11_HOSTS:-}"
REMOTE_DIR="${PDP11_REMOTE_DIR:-tmp-$(date +%F)}"
readonly REMOTE_DIR
readonly HELLO_DIR="${BUILD}/hello"
readonly HARNESS="${REPO}/test/harness"
readonly HARNESS_PATH="${REPO}/scripts:${HARNESS}"
JOBS="$(nproc)"
readonly JOBS

readonly TARGET="pdp11-aout"
readonly GNU_URL="https://ftpmirror.gnu.org/gnu"

readonly BINUTILS="binutils-2.47"
readonly BINUTILS_SHA256="154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff"
readonly GCC="gcc-16.2.0"
readonly GCC_SHA256="e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e"
readonly APOUT_COMMIT="e469976542b1e28c90a504c69bdf0bc0704764ef"
readonly APOUT_SHA256="489bc06dbb31163b5123033bebc0c071047194fddcbb37303d8e721a8961b6e3"
readonly DASH="dash-0.5.13.5"
readonly DASH_SHA256="40090101a2a491f13e901d3d48e90414f26634628b9bfff35ff540363c227a7d"
readonly OKSH="oksh-7.9"
readonly OKSH_SHA256="51b2d92515950c959dbf24f6fc33336db8c0526c2a50fee4ca598a18a6114a49"
readonly KILO_COMMIT="323d93b29bd89a2cb446de90c4ed4fea1764176e"
readonly KILO_SHA256="79e62c23fdf369fa0cbbeaab9fd8ae2848dcc0156faf6efc89ea274528b39723"
readonly SMOOSH_COMMIT="cc67dbe6a4953e51431997eac025b5e3f46c3d2d"
readonly SMOOSH_SHA256="3c666e8b986491728095232db41920d0f2b2d04bfa935b94077357a6755a20e0"
readonly SMOOSH_UTILS="argv fds getenv readdir"
readonly KIT="211bsd_rpset.tgz"
readonly KIT_SHA256="91737bebeb6c3c909b3b09b94741bf5b6d3042976902100d3a7d60511eb2f6f7"
readonly DISK="211bsd_rp.dsk"
readonly DISK_SHA256="570ef17586bc1ee6ac72a752db9eea4f8aa944a59d4b03869c3bf71178a158d5"
readonly CRT0_457_SHA256="adc38ddc43a2b923aa7bc95debb5d499f94b5353a2ef358df567baa4437276aa"
readonly LIBC_457_SHA256="cb09eb8a24c96dc43de6e5506cacb56635d6f59fc95cf5d24140e57d954705c6"
readonly LIBM_457_SHA256="7a074b2a8702adf0f4f055a614134ceae2c5881ddf5def2d130358141ecd7e4f"
readonly LD_457_SHA256="dcb80ac3fb3c685ee694127582ded989ccd1a7b47ec3c098786fb33504fe8f64"
readonly INCLUDE_457_TAR="2.11BSD-pl457-usr-include.tar"
readonly INCLUDE_457_SHA256="4fad8ade1b95494e7ac37b706d1470938faf77cd3221b29f9a9363183a8ad0ee"

# Members of libcompat.a, in archive order. Those with floating point reference
# fltused, so they come before fltfmt, which defines it. GNU ld pulls members in
# one pass through the archive, so a program with no fltused reference pulls vfmt
# and then satisfies __fmt_float from nofltfmt, not fltfmt. The printf entry points
# come before vfmt so that it is pulled in the same pass.
readonly COMPAT_MEMBERS=(math strtod difftime fltfmt vfprintf vsnprintf vfmt nofltfmt
  alloc asprintf assert bsearch calloc ctype exit fopen getline libgen locale memchr memcmp
  putenv setjmp stdio stdlib strcmp string strncmp strsignal strtoll termios time unistd wchar wctype
  wrap)
# Members that return to their caller after calling a function pointer, so they
# need csv frames to restore the caller's overlay.
readonly COMPAT_CSV_MEMBERS=(bsearch)
readonly COMPAT_DRIVER="${TOOLS}/bin/pdp11-2bsd-cc"
# Links overlay programs (scripts/ovld.py) with COMPAT_DRIVER and the native ld.
readonly OVERLAY_DRIVER="${TOOLS}/bin/pdp11-2bsd-ovld"

readonly ALL_STAGES=(fetch binutils gcc apout image sysroot check_bfd libc hello
  run_apout run_guest)
readonly EXPECTED_OUTPUT="hello, world"
readonly ABI_LEVELS="O0 O1 O2 Os"

err() {
  echo "build.sh: $*" >&2
}

die() {
  err "$@"
  exit 1
}

# Check a file against a SHA-256 hash; returns nonzero on a mismatch.
hash_matches() {
  local -r path="$1"
  local -r hash="$2"
  [[ -f "${path}" ]] && echo "${hash}  ${path}" | sha256sum --check --status
}

# Download a file unless a copy with the expected hash is already present.
fetch_file() {
  local -r url="$1"
  local -r path="$2"
  local -r hash="$3"
  if hash_matches "${path}" "${hash}"; then
    return 0
  fi
  mkdir -p "$(dirname "${path}")"
  curl -fsSL -C - --retry 5 --connect-timeout 30 -o "${path}" "${url}"
  hash_matches "${path}" "${hash}" || die "bad SHA-256: ${path}"
}

stage_fetch() {
  fetch_file "${GNU_URL}/binutils/${BINUTILS}.tar.xz" \
    "${DL}/gnu/${BINUTILS}.tar.xz" "${BINUTILS_SHA256}"
  fetch_file "${GNU_URL}/gcc/${GCC}/${GCC}.tar.xz" \
    "${DL}/gnu/${GCC}.tar.xz" "${GCC_SHA256}"
  fetch_file "https://github.com/DoctorWkt/Apout/archive/${APOUT_COMMIT}.tar.gz" \
    "${DL}/apout/Apout-HEAD.tar.gz" "${APOUT_SHA256}"
  fetch_file "https://www.retro11.de/data/oc_w11/oskits/${KIT}" \
    "${DL}/kit/${KIT}" "${KIT_SHA256}"
}

stage_binutils() {
  rm -rf "${SRC:?}/${BINUTILS}" "${BUILD:?}/binutils"
  mkdir -p "${SRC}" "${BUILD}/binutils"
  tar xf "${DL}/gnu/${BINUTILS}.tar.xz" -C "${SRC}"
  local patch_file
  for patch_file in "${REPO}"/patches/binutils/*.patch; do
    patch -d "${SRC}/${BINUTILS}" -p1 --quiet <"${patch_file}"
  done
  (
    cd "${BUILD}/binutils"
    "${SRC}/${BINUTILS}/configure" --target="${TARGET}" --prefix="${TOOLS}" \
      --disable-nls --disable-werror --disable-gdb --disable-gdbserver \
      --disable-sim --disable-gprofng MAKEINFO=true
    make -j"${JOBS}" MAKEINFO=true
    make install MAKEINFO=true
  ) >"${BUILD}/binutils.log" 2>&1 || die "binutils failed: ${BUILD}/binutils.log"
}

stage_gcc() {
  rm -rf "${SRC:?}/${GCC}" "${BUILD:?}/gcc"
  mkdir -p "${SRC}" "${BUILD}/gcc"
  tar xf "${DL}/gnu/${GCC}.tar.xz" -C "${SRC}"
  local patch_file
  for patch_file in "${REPO}"/patches/gcc/*.patch; do
    patch -d "${SRC}/${GCC}" -p1 --quiet <"${patch_file}"
  done
  (
    cd "${SRC}/${GCC}"
    ./contrib/download_prerequisites
    cd "${BUILD}/gcc"
    PATH="${TOOLS_PATH}"
    "${SRC}/${GCC}/configure" --target="${TARGET}" --prefix="${TOOLS}" \
      --enable-languages=c --without-headers --with-gnu-as --with-gnu-ld \
      --disable-nls --disable-shared --disable-threads --disable-libssp \
      --disable-libgomp --disable-libquadmath --disable-libatomic \
      --disable-multilib MAKEINFO=true
    make -j"${JOBS}" MAKEINFO=true
    make install MAKEINFO=true
  ) >"${BUILD}/gcc.log" 2>&1 || die "gcc failed: ${BUILD}/gcc.log"
}

stage_apout() {
  rm -rf "${SRC:?}/apout"
  mkdir -p "${SRC}/apout" "${BUILD}"
  tar xzf "${DL}/apout/Apout-HEAD.tar.gz" -C "${SRC}/apout" --strip-components=1
  patch -d "${SRC}/apout" -p1 --quiet <"${REPO}/patches/apout/max-args.patch"
  make -C "${SRC}/apout" -j"${JOBS}" >"${BUILD}/apout.log" 2>&1 \
    || die "apout failed: ${BUILD}/apout.log"
}

# Restore the working disk from the kit, which is never modified.
stage_image() {
  mkdir -p "${IMAGES}"
  tar xzf "${DL}/kit/${KIT}" -C "${IMAGES}"
  hash_matches "${IMAGES}/${DISK}" "${DISK_SHA256}" \
    || die "bad SHA-256: ${IMAGES}/${DISK}"
  cp "${REPO}/scripts/simh.ini" "${IMAGES}/simh.ini"
}

stage_sysroot() {
  local -r archive="${BUILD}/sysroot.tar.Z"
  mkdir -p "${BUILD}"
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" pull "${IMAGES}" "${archive}"
  rm -rf "${SYSROOT:?}"
  mkdir -p "${SYSROOT}"
  gzip -dc "${archive}" | tar xf - -C "${SYSROOT}" --no-same-owner
  chmod -R u+rwX "${SYSROOT}"
}

# Make an archive of native libc.a usable with GNU ld, which rescans an archive
# until nothing more is pulled. In the native order, doprnt.o follows fakcu.o, so
# a program with sprintf and exit would pull the empty _cleanup in fakcu.o, then
# the real one in findiop.o through strout.o. Moving every member after fakcu.o to
# just before strout.o puts fakcu.o last, and keeps fltpr.o, doprnt.o, and
# ffltpr.o in order.
index_libc() {
  local -r archive="$1"
  local -a members
  mapfile -t members < <("${TOOLS}/bin/${TARGET}-ar" t "${archive}" \
    | sed '1,/^fakcu\.o$/d')
  "${TOOLS}/bin/${TARGET}-ar" mb strout.o "${archive}" "${members[@]}"
  "${TOOLS}/bin/${TARGET}-ranlib" "${archive}"
}

# Index a copy of libc.a, leaving the native archive as pulled.
stage_libc() {
  mkdir -p "${SYSROOT}/cross"
  cp "${SYSROOT}/lib/libc.a" "${SYSROOT}/cross/libc.a"
  index_libc "${SYSROOT}/cross/libc.a"
}

# Check that objcopy preserves the relocations of a native object.
stage_check_bfd() {
  local -r output="${BUILD}/crt0-objcopy.o"
  "${TOOLS}/bin/${TARGET}-objcopy" "${SYSROOT}/lib/crt0.o" "${output}"
  cmp "${SYSROOT}/lib/crt0.o" "${output}" \
    || die "objcopy changed the native crt0.o"
}

stage_hello() {
  local -r cc="${TOOLS}/bin/${TARGET}-gcc"
  local gcc_include libgcc source
  gcc_include="$("${cc}" -print-file-name=include)"
  libgcc="$("${cc}" -print-libgcc-file-name)"
  local -r cflags=(-std=gnu89 -O1 -fno-builtin -nostdinc
    -isystem "${SYSROOT}/usr/include" -isystem "${gcc_include}")
  mkdir -p "${HELLO_DIR}"
  for source in hello main_stub; do
    "${cc}" "${cflags[@]}" -c "${REPO}/test/${source}.c" -o "${HELLO_DIR}/${source}.o"
  done
  link_native "${SYSROOT}" -n 0410 "${HELLO_DIR}/hello.0410" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
  link_native "${SYSROOT}" -z 0411 "${HELLO_DIR}/hello.0411" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
}

# Link objects against a sysroot's crt0 and libc and check the a.out magic.
# Arguments: sysroot, ld flag, magic number, output file, objects...
link_native() {
  local -r sysroot="$1"
  local -r flag="$2"
  local -r magic="$3"
  local -r output="$4"
  shift 4
  local libgcc actual
  libgcc="$("${TOOLS}/bin/${TARGET}-gcc" -print-libgcc-file-name)"
  "${TOOLS}/bin/${TARGET}-ld" "${flag}" -o "${output}" \
    "${sysroot}/lib/crt0.o" "$@" -L"${sysroot}/cross" -lc "${libgcc}" -lc
  actual="$(od -An -o -N2 "${output}" | tr -d ' ')"
  [[ "${actual}" == "00${magic}" ]] \
    || die "${output}: magic ${actual}, expected ${magic}"
}

# Run scripts/remote.py, which reads PDP11_USER and PDP11_PASSWORD.
remote() {
  python3 "${REPO}/scripts/remote.py" "$@"
}

# Run a test driver in test/harness, which imports modules from scripts and from
# test/harness. Arguments: driver name without .py, its arguments...
harness() {
  local -r name="$1"
  shift
  PYTHONPATH="${HARNESS_PATH}" python3 "${HARNESS}/${name}.py" "$@"
}

# Copy a patch level 457 file from PDP11_457_DIR, or fetch it from PDP11_HOST, and
# check its hash. Arguments: directory on the machine, local directory, name, hash.
get_457_file() {
  local -r remote_dir="$1"
  local -r local_dir="$2"
  local -r name="$3"
  local -r hash="$4"
  mkdir -p "${local_dir}"
  if [[ -n "${PDP11_457_DIR:-}" ]]; then
    cp "${PDP11_457_DIR}/${name}" "${local_dir}/${name}"
  else
    [[ -n "${HARDWARE_HOST}" ]] || die "stage sysroot_457 needs PDP11_457_DIR or PDP11_HOST"
    remote get "${HARDWARE_HOST}" "${remote_dir}" "${local_dir}" "${name}"
  fi
  hash_matches "${local_dir}/${name}" "${hash}" \
    || die "${name} is not the expected patch level 457 file"
}

# Get the native crt0.o, libc.a, libm.a, and ld, index copies of the archives,
# and unpack the headers.
stage_sysroot_457() {
  mkdir -p "${SYSROOT_457}/cross"
  get_457_file /lib "${SYSROOT_457}/lib" crt0.o "${CRT0_457_SHA256}"
  get_457_file /lib "${SYSROOT_457}/lib" libc.a "${LIBC_457_SHA256}"
  get_457_file /usr/lib "${SYSROOT_457}/usr/lib" libm.a "${LIBM_457_SHA256}"
  get_457_file /bin "${SYSROOT_457}/bin" ld "${LD_457_SHA256}"
  cp "${SYSROOT_457}/lib/libc.a" "${SYSROOT_457}/usr/lib/libm.a" \
    "${SYSROOT_457}/cross/"
  index_libc "${SYSROOT_457}/cross/libc.a"
  "${TOOLS}/bin/${TARGET}-ranlib" "${SYSROOT_457}/cross/libm.a"
  hash_matches "${DL}/pl457/${INCLUDE_457_TAR}" "${INCLUDE_457_SHA256}" \
    || die "${DL}/pl457/${INCLUDE_457_TAR}: missing or not the expected file"
  tar xf "${DL}/pl457/${INCLUDE_457_TAR}" -C "${SYSROOT_457}"
}

stage_hello_457() {
  local -r output_dir="${BUILD}/457"
  mkdir -p "${output_dir}"
  link_native "${SYSROOT_457}" -n 0410 "${output_dir}/hello457.0410" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
  link_native "${SYSROOT_457}" -z 0411 "${output_dir}/hello457.0411" \
    "${HELLO_DIR}/hello.o" "${HELLO_DIR}/main_stub.o"
}

# Upload hello, linked against both libc versions, and run it on each machine.
stage_run_hardware() {
  local -r files=("${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411"
    "${BUILD}/457/hello457.0410" "${BUILD}/457/hello457.0411")
  local host
  for host in ${HARDWARE_HOSTS}; do
    remote put "${host}" "${REMOTE_DIR}" "${files[@]}"
    remote run "${host}" "${REMOTE_DIR}" "${EXPECTED_OUTPUT}" "${files[@]}"
  done
}

# Compile the ABI test sources with the native cc on a real machine, and fetch
# the objects and a natively linked baseline.
stage_abi_native() {
  local -r native_dir="${BUILD}/abi/native"
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${REPO}/test/abi/abi.h" \
    "${REPO}/test/abi/abi_main.c" "${REPO}/test/abi/abi_lib.c"
  remote sh "${HARDWARE_HOST}" "${REMOTE_DIR}" \
    "cc -O -c abi_main.c ; echo main-rc=\$status" \
    "cc -O -c abi_lib.c ; echo lib-rc=\$status" \
    "cc -o abi.native abi_main.o abi_lib.o ; echo link-rc=\$status"
  remote get "${HARDWARE_HOST}" "${REMOTE_DIR}" "${native_dir}" \
    abi_main.o abi_lib.o abi.native
  [[ -s "${native_dir}/abi_main.o" && -s "${native_dir}/abi_lib.o" ]] \
    || die "native cc did not produce the ABI objects"
}

# Compile test sources with GCC at each optimization level and link every
# pairing of GCC and native objects, as 0410 and 0411. Binaries are named
# abi.<main>-<lib>-<level>.<magic>, abi.math-<level>.<magic>, and
# abi.native-native.<magic>.
stage_abi_link() {
  local -r abi_dir="${BUILD}/abi"
  local -r cc="${TOOLS}/bin/${TARGET}-gcc"
  local gcc_include level source
  gcc_include="$("${cc}" -print-file-name=include)"
  rm -f "${abi_dir}"/abi.*-*.04*
  mkdir -p "${abi_dir}"
  "${cc}" -std=gnu89 -O1 -c "${REPO}/test/main_stub.c" \
    -o "${abi_dir}/main_stub.o"
  for level in ${ABI_LEVELS}; do
    mkdir -p "${abi_dir}/gcc-${level}"
    for source in abi/abi_main abi/abi_lib math/math_main math/math_ops \
      math/bitfield_ops; do
      "${cc}" -std=gnu89 "-${level}" -fno-builtin -nostdinc \
        -isystem "${SYSROOT}/usr/include" -isystem "${gcc_include}" \
        -I"${REPO}/test/abi" -I"${REPO}/test/math" \
        -c "${REPO}/test/${source}.c" \
        -o "${abi_dir}/gcc-${level}/$(basename "${source}").o"
    done
    link_abi_pairs "${abi_dir}" "${level}" -n 0410
    link_abi_pairs "${abi_dir}" "${level}" -z 0411
  done
  link_abi "${abi_dir}/abi.native-native" -n 0410 \
    "${abi_dir}/native/abi_main.o" "${abi_dir}/native/abi_lib.o"
  link_abi "${abi_dir}/abi.native-native" -z 0411 \
    "${abi_dir}/native/abi_main.o" "${abi_dir}/native/abi_lib.o"
}

# Arguments: ABI directory, optimization level, ld flag, magic number.
link_abi_pairs() {
  local -r abi_dir="$1"
  local -r level="$2"
  local -r flag="$3"
  local -r magic="$4"
  local -r gcc_dir="${abi_dir}/gcc-${level}"
  local -r native_dir="${abi_dir}/native"
  link_abi "${abi_dir}/abi.gcc-gcc-${level}" "${flag}" "${magic}" \
    "${gcc_dir}/abi_main.o" "${gcc_dir}/abi_lib.o"
  link_abi "${abi_dir}/abi.gcc-native-${level}" "${flag}" "${magic}" \
    "${gcc_dir}/abi_main.o" "${native_dir}/abi_lib.o"
  link_abi "${abi_dir}/abi.native-gcc-${level}" "${flag}" "${magic}" \
    "${native_dir}/abi_main.o" "${gcc_dir}/abi_lib.o"
  link_abi "${abi_dir}/abi.math-${level}" "${flag}" "${magic}" \
    "${gcc_dir}/math_main.o" "${gcc_dir}/math_ops.o" "${gcc_dir}/bitfield_ops.o"
}

# Arguments: output name without magic, ld flag, magic number, objects...
link_abi() {
  local -r name="$1"
  local -r flag="$2"
  local -r magic="$3"
  shift 3
  link_native "${SYSROOT_457}" "${flag}" "${magic}" "${name}.${magic}" "$@" \
    "${BUILD}/abi/main_stub.o"
}

# Build libcompat.a and the driver that uses it with the ISO headers. The driver
# links 0411 by default. -Wl,-n gives 0410.
stage_compat() {
  local -r compat_dir="${BUILD}/compat"
  local -r specs="${compat_dir}/2bsd.specs"
  local -r cc="${TOOLS}/bin/${TARGET}-gcc"
  local -a objects=() member_flags
  local gcc_include member
  gcc_include="$("${cc}" -print-file-name=include)"
  rm -rf "${compat_dir}"
  mkdir -p "${compat_dir}"
  cat > "${specs}" << EOF
*startfile:
${SYSROOT_457}/lib/crt0.o

*endfile:


*link:
-z -L${compat_dir} -L${SYSROOT_457}/cross

*link_gcc_c_sequence:
-lcompat -lc -lgcc -lc -lcompat
EOF
  cat > "${COMPAT_DRIVER}" << EOF
#!/bin/sh
exec "${cc}" -specs="${specs}" -nostdinc -isystem "${REPO}/compat/include" \
  -isystem "${gcc_include}" -idirafter "${SYSROOT_457}/usr/include" "\$@"
EOF
  cat > "${OVERLAY_DRIVER}" << EOF
#!/bin/sh
exec python3 -I "${REPO}/scripts/ovld.py" --cc "${COMPAT_DRIVER}" \
  --apout "${SRC}/apout/apout" --ld "${SYSROOT_457}/bin/ld" \
  --system-library "${compat_dir}" --system-library "${SYSROOT_457}/cross" \
  --system-library "$(dirname "$("${cc}" -print-libgcc-file-name)")" "\$@"
EOF
  chmod +x "${COMPAT_DRIVER}" "${OVERLAY_DRIVER}"
  for member in "${COMPAT_MEMBERS[@]}"; do
    member_flags=()
    if [[ " ${COMPAT_CSV_MEMBERS[*]} " == *" ${member} "* ]]; then
      member_flags=(-mcsv)
    fi
    "${COMPAT_DRIVER}" -Os -Wall -Wextra -Werror "${member_flags[@]}" \
      -I"${REPO}/compat/lib" \
      -c "${REPO}/compat/lib/${member}.c" -o "${compat_dir}/${member}.o"
    objects+=("${compat_dir}/${member}.o")
  done
  "${TOOLS}/bin/${TARGET}-ar" rcs "${compat_dir}/libcompat.a" "${objects[@]}"
  # The same setup as the default for pdp11-aout-gcc, unless -nostdinc is given,
  # so that programs get compat setjmp and longjmp. With -nostdinc, the headers,
  # startup file, and libraries are left to the command line, as before.
  cat > "$(dirname "$("${cc}" -print-libgcc-file-name)")/specs" << EOF
*cpp:
+ %{!nostdinc:-nostdinc -isystem ${REPO}/compat/include -isystem ${gcc_include} -idirafter ${SYSROOT_457}/usr/include}

*startfile:
%{nostdinc:%{!shared:%{pg:gcrt0%O%s}%{!pg:%{p:mcrt0%O%s}%{!p:crt0%O%s}}}} %{!nostdinc:${SYSROOT_457}/lib/crt0.o}

*link:
+ %{!nostdinc:-z -L${compat_dir} -L${SYSROOT_457}/cross}

*link_gcc_c_sequence:
%{nostdinc:%G %{!nolibc:%L %G}} %{!nostdinc:-lcompat -lc -lgcc -lc -lcompat}
EOF
}

# Build the compat test at each optimization level as 0410 and 0411, check which
# programs get real floating point output, and run the test on a real machine.
stage_compat_test() {
  local -r test_dir="${BUILD}/compat/test"
  local -r source="${REPO}/test/compat"
  local -a files=()
  local level
  rm -rf "${test_dir}"
  mkdir -p "${test_dir}"
  for level in ${ABI_LEVELS}; do
    "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Werror -Wl,-n \
      -o "${test_dir}/compat-${level}.0410" "${source}/compat_test.c" -lm
    "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Werror \
      -o "${test_dir}/compat-${level}.0411" "${source}/compat_test.c" -lm
    files+=("${test_dir}/compat-${level}.0410" "${test_dir}/compat-${level}.0411")
  done
  "${COMPAT_DRIVER}" -Os -o "${test_dir}/nofloat" "${source}/compat_nofloat.c"
  "${COMPAT_DRIVER}" -c -o "${test_dir}/termios_first.o" "${source}/compat_termios_first.c"
  "${COMPAT_DRIVER}" -c -o "${test_dir}/param_first.o" "${source}/compat_param_first.c"
  "${COMPAT_DRIVER}" -std=gnu99 -c -o "${test_dir}/time_first.o" \
    "${source}/compat_time_first.c"
  "${COMPAT_DRIVER}" -std=gnu99 -c -o "${test_dir}/sys_time_first.o" \
    "${source}/compat_sys_time_first.c"
  # Not grep -q: it stops reading, and nm killed by SIGPIPE fails the pipeline.
  "${TOOLS}/bin/${TARGET}-nm" "${test_dir}/compat-Os.0411" | grep ' _ecvt$' >/dev/null \
    || die "compat test has no floating point output"
  if "${TOOLS}/bin/${TARGET}-nm" "${test_dir}/nofloat" | grep ' _ecvt$' >/dev/null; then
    die "program with no floating point links floating point output"
  fi
  files+=("${test_dir}/nofloat")
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${files[@]}"
  remote run "${HARDWARE_HOST}" "${REMOTE_DIR}" "compat: ok" "${files[@]}"
}

# Build the kilo editor with the compat driver at each optimization level.
stage_kilo() {
  local -r kilo_dir="${BUILD}/kilo"
  local level
  fetch_file "https://github.com/antirez/kilo/archive/${KILO_COMMIT}.tar.gz" \
    "${DL}/kilo/kilo-${KILO_COMMIT}.tar.gz" "${KILO_SHA256}"
  rm -rf "${SRC:?}/kilo" "${kilo_dir}"
  mkdir -p "${SRC}/kilo" "${kilo_dir}"
  tar xzf "${DL}/kilo/kilo-${KILO_COMMIT}.tar.gz" -C "${SRC}/kilo" --strip-components=1
  patch -d "${SRC}/kilo" -p1 --quiet <"${REPO}/ports/kilo/kilo.patch"
  for level in ${ABI_LEVELS}; do
    "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Wno-char-subscripts \
      -Wno-unterminated-string-initialization -o "${kilo_dir}/kilo-${level}" \
      "${SRC}/kilo/kilo.c"
  done
  "${COMPAT_DRIVER}" -Os -Wl,-n -w -o "${kilo_dir}/kilo-0410" "${SRC}/kilo/kilo.c"
}

# Edit a file with each kilo binary in a telnet session on a real machine.
stage_kilo_test() {
  harness kilotest "${HARDWARE_HOST}" "${REMOTE_DIR}" \
    "${BUILD}"/kilo/kilo-*
}

# Build dash with the compat driver, with its text cut to fit in 64K. mksignames runs
# on the host, so it reads signal numbers from a header made from the native one.
# builtins.def comes from the preprocessor, so it is made without the forced include.
stage_dash() {
  local -r dash_dir="${BUILD}/dash"
  local -r host_dir="${BUILD}/dash-host"
  # dash with the printf builtin has more than 64K of text, so it is linked
  # with overlays.
  local -r common_flags="-Os -w -mcsv"
  local -r small_flags="-include ${REPO}/ports/dash/dash.h -DHAVE_STRTOIMAX -DHAVE_STRTOUMAX"
  fetch_file "http://gondor.apana.org.au/~herbert/dash/files/${DASH}.tar.gz" \
    "${DL}/dash/${DASH}.tar.gz" "${DASH_SHA256}"
  rm -rf "${SRC:?}/dash" "${dash_dir}" "${host_dir}"
  mkdir -p "${SRC}/dash" "${dash_dir}" "${host_dir}"
  tar xzf "${DL}/dash/${DASH}.tar.gz" -C "${SRC}/dash" --strip-components=1
  patch -d "${SRC}/dash" -p1 --quiet <"${REPO}/ports/dash/dash.patch"
  grep -E '^#define[[:space:]]+(SIG[A-Z0-9]+|NSIG)[[:space:]]' \
    "${SYSROOT_457}/sys/h/signal.h" | grep -vE 'SIG_|SIGSTKSZ|MINSIG' \
    >"${host_dir}/signal.h"
  (
    cd "${dash_dir}"
    "${SRC}/dash/configure" --host=pdp11-aout --without-libedit --disable-fnmatch \
      --disable-glob --disable-lineno --disable-memfd-create \
      ac_cv_func_getrlimit=no CC="${COMPAT_DRIVER}" CFLAGS="${common_flags}" \
      CC_FOR_BUILD="gcc -I${host_dir}"
    make -C src builtins.def
    make -j"${JOBS}" CFLAGS="${common_flags} ${small_flags}" \
      CCLD="${OVERLAY_DRIVER} --verbose"
  ) >"${BUILD}/dash.log" 2>&1 || die "dash failed: ${BUILD}/dash.log"
}

# Run the test script and an interactive session with dash on a real machine.
# Link test/overlay with its two overlay files in overlays, and run it under
# apout and on a real machine.
stage_overlay_test() {
  local -r dir="${BUILD}/overlay"
  local -r program="${dir}/overlay"
  local name output
  rm -rf "${dir}"
  mkdir -p "${dir}"
  for name in main a b; do
    "${COMPAT_DRIVER}" -Os -mcsv -Wall -Wextra -Werror \
      -c "${REPO}/test/overlay/overlay_${name}.c" -o "${dir}/overlay_${name}.o"
  done
  "${OVERLAY_DRIVER}" --verbose --overlay "${dir}/overlay_a.o" \
    --overlay "${dir}/overlay_b.o" -o "${program}" "${dir}/overlay_main.o" \
    "${dir}/overlay_a.o" "${dir}/overlay_b.o"
  output="$(APOUT_ROOT="${SYSROOT}" "${SRC}/apout/apout" "${program}")" \
    || die "overlay: nonzero exit under apout: ${output}"
  [[ "${output}" == "overlay: ok" ]] \
    || die "overlay: unexpected output under apout: ${output}"
  echo "apout ${output}"
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${program}"
  remote run "${HARDWARE_HOST}" "${REMOTE_DIR}" "overlay: ok" "${program}"
}

# Build oksh with emacs line editing, linked with overlays. configure
# runs a test program, so it is skipped, and ports/oksh/pconfig.h replaces its own.
stage_oksh() {
  local -r oksh_dir="${BUILD}/oksh"
  fetch_file "https://github.com/ibara/oksh/releases/download/${OKSH}/${OKSH}.tar.gz" \
    "${DL}/oksh/${OKSH}.tar.gz" "${OKSH_SHA256}"
  rm -rf "${oksh_dir}"
  mkdir -p "${oksh_dir}"
  tar xzf "${DL}/oksh/${OKSH}.tar.gz" -C "${oksh_dir}" --strip-components=1
  patch -d "${oksh_dir}" -p1 --quiet <"${REPO}/ports/oksh/oksh.patch"
  (
    cd "${oksh_dir}"
    CC="${COMPAT_DRIVER}" CFLAGS="-Os -w -mcsv -DSMALL" ./configure --no-thanks
    cp "${REPO}/ports/oksh/pconfig.h" pconfig.h
    make -j"${JOBS}" CCLD="${OVERLAY_DRIVER} --verbose"
  ) >"${BUILD}/oksh.log" 2>&1 || die "oksh failed: ${BUILD}/oksh.log"
}

stage_oksh_test() {
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${BUILD}/oksh/oksh" \
    "${REPO}/ports/oksh/oksh_test.sh"
  remote sh "${HARDWARE_HOST}" "${REMOTE_DIR}" "chmod 755 oksh" \
    "./oksh oksh_test.sh" | grep -a '^oksh: ok' \
    || die "oksh test failed on ${HARDWARE_HOST}"
  harness okshtest "${HARDWARE_HOST}" "${REMOTE_DIR}"
}

stage_dash_test() {
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${BUILD}/dash/src/dash" \
    "${REPO}/ports/dash/dash_test.sh"
  remote sh "${HARDWARE_HOST}" "${REMOTE_DIR}" "chmod 755 dash" \
    "./dash dash_test.sh" | grep -a '^dash: ok' \
    || die "dash test failed on ${HARDWARE_HOST}"
  harness dashtest "${HARDWARE_HOST}" "${REMOTE_DIR}"
}

# Run the smoosh shell tests with dash on SIMH. Only the suite's tests directory is
# unpacked, and its helper programs are built for the guest. Results go to
# build/dash-smoosh, with counts and failures in summary.txt.
stage_dash_smoosh() {
  local -r suite="${SRC}/smoosh"
  local -r bin_dir="${BUILD}/dash-smoosh-bin"
  local -r results="${BUILD}/dash-smoosh"
  local util
  fetch_file "https://github.com/mgree/smoosh/archive/${SMOOSH_COMMIT}.tar.gz" \
    "${DL}/smoosh/smoosh-${SMOOSH_COMMIT}.tar.gz" "${SMOOSH_SHA256}"
  rm -rf "${suite:?}" "${bin_dir}" "${results}"
  mkdir -p "${suite}" "${bin_dir}"
  tar xzf "${DL}/smoosh/smoosh-${SMOOSH_COMMIT}.tar.gz" -C "${suite}" \
    --strip-components=2 "smoosh-${SMOOSH_COMMIT}/tests"
  cp "${BUILD}/dash/src/dash" "${bin_dir}/dash"
  "${COMPAT_DRIVER}" -Os -Wall -Wextra -o "${bin_dir}/timeout" \
    "${REPO}/ports/dash/timeout.c"
  for util in ${SMOOSH_UTILS}; do
    "${COMPAT_DRIVER}" -Os -w -o "${bin_dir}/${util}" "${suite}/util/${util}.c"
  done
  make_simh_scratch "${BUILD}/dash-smoosh-simh"
  harness smoosh run "${BUILD}/dash-smoosh-simh" \
    "${suite}/shell" "${bin_dir}" "${results}"
}

# Run GCC's execute tests through DejaGnu. The server to start is the rest of
# the arguments, and the socket is added as its last. PDP11_TORTURE_TESTS selects
# tests, such as "execute.exp=2000*". PDP11_TORTURE_LEVEL sets the optimization
# level, such as O2, with O1 as the default. PDP11_TORTURE_COMPAT=1 uses the
# compat headers and library, which stage compat builds, in place of the native
# headers. PDP11_TORTURE_CSV=1 compiles the tests with -mcsv. Results are saved
# as build/<name>-<level>.sum and .log.
run_torture() {
  local -r name="$1"
  shift
  local -r level="${PDP11_TORTURE_LEVEL:-O1}"
  local -r lib="${BUILD}/torture-lib"
  local -r socket="${BUILD}/torture.socket"
  local -r tests="${PDP11_TORTURE_TESTS:-execute.exp}"
  # -nostdinc turns off the compat default in the installed specs, which xgcc
  # also reads.
  local board_cflags="-nostdinc -isystem ${BUILD}/gcc/gcc/include"
  local board_ldflags="${lib}/main_stub.o"
  board_cflags+=" -isystem ${BUILD}/gcc/gcc/include-fixed -isystem ${SYSROOT}/usr/include"
  local server_pid status=0
  if [[ -n "${PDP11_TORTURE_COMPAT:-}" ]]; then
    board_cflags="-specs=${BUILD}/compat/2bsd.specs -nostdinc"
    board_cflags+=" -isystem ${REPO}/compat/include"
    board_cflags+=" -isystem $("${TOOLS}/bin/${TARGET}-gcc" -print-file-name=include)"
    board_cflags+=" -idirafter ${SYSROOT_457}/usr/include"
    board_ldflags=""
  fi
  if [[ -n "${PDP11_TORTURE_CSV:-}" ]]; then
    board_cflags+=" -mcsv"
  fi
  mkdir -p "${lib}"
  cp "${SYSROOT_457}/lib/crt0.o" "${SYSROOT_457}/cross/libc.a" \
    "${SYSROOT_457}/cross/libm.a" "${lib}/"
  "${TOOLS}/bin/${TARGET}-gcc" -std=gnu89 -O1 -c "${REPO}/test/main_stub.c" \
    -o "${lib}/main_stub.o"
  rm -f "${socket}"
  "$@" "${socket}" &
  server_pid=$!
  # Stop the server even if the tests fail or the stage is interrupted.
  # shellcheck disable=SC2064
  trap "kill ${server_pid} 2>/dev/null" EXIT
  while [[ ! -S "${socket}" ]]; do
    sleep 1
    kill -0 "${server_pid}" 2>/dev/null || die "test server did not start"
  done
  (
    cd "${BUILD}/gcc/gcc"
    env PATH="${TOOLS_PATH}" \
      DEJAGNU="${REPO}/test/dejagnu/site.exp" \
      PDP11_TORTURE_LIB="${lib}" \
      PDP11_TORTURE_CFLAGS="${board_cflags}" \
      PDP11_TORTURE_LDFLAGS="${board_ldflags}" \
      PDP11_TORTURE_LEVEL="-${level}" \
      PDP11_TORTURE_SERVER="${HARNESS}/testserver.py" \
      PYTHONPATH="${HARNESS_PATH}" \
      PDP11_TORTURE_SOCKET="${socket}" \
      make check-gcc RUNTESTFLAGS="--target_board=pdp11-2bsd ${tests}"
  ) >"${BUILD}/${name}.log" 2>&1 || status=$?
  kill "${server_pid}" 2>/dev/null || true
  trap - EXIT
  cp "${BUILD}/gcc/gcc/testsuite/gcc/gcc.sum" "${BUILD}/${name}-${level}.sum"
  cp "${BUILD}/gcc/gcc/testsuite/gcc/gcc.log" "${BUILD}/${name}-${level}.log"
  tail -15 "${BUILD}/${name}-${level}.sum"
  return "${status}"
}

stage_torture() {
  run_torture torture harness testserver serve \
    "${HARDWARE_HOST}" "${REMOTE_DIR}"
}

# Make a scratch copy of the kit image in a directory, with a second disk for
# transfers. The driver refuses a drive with no label, so the transfer disk starts
# with the first blocks of the system disk.
make_simh_scratch() {
  local -r image="$1"
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  rm -rf "${image}"
  mkdir -p "${image}"
  cp "${IMAGES}/${DISK}" "${image}/${DISK}"
  cp "${HARNESS}/simh-torture.ini" "${image}/simh.ini"
  dd if="${IMAGES}/${DISK}" of="${image}/transfer.dsk" bs=512 count=2 status=none
  truncate --reference="${IMAGES}/${DISK}" "${image}/transfer.dsk"
}

# Run the same tests on SIMH, in a scratch copy of the kit image.
stage_torture_simh() {
  local -r image="${BUILD}/torture-simh"
  make_simh_scratch "${image}"
  run_torture torture-simh harness simhserver serve \
    "${image}"
}

stage_abi_hardware() {
  local -r files=("${BUILD}"/abi/abi.*-*.04*)
  local -r native="${BUILD}/abi/native/abi.native"
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${files[@]}"
  remote run "${HARDWARE_HOST}" "${REMOTE_DIR}" "abi: ok" "${native}" "${files[@]}"
}

# SIMH uploads go over the console, so this runs only the -O1 0410 builds and
# the native baseline.
stage_abi_guest() {
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" run "${IMAGES}" "abi: ok" \
    "${BUILD}"/abi/abi.*-O1.0410 "${BUILD}/abi/abi.native-native.0410"
}

stage_run_apout() {
  local magic output
  for magic in 0410 0411; do
    output="$(APOUT_ROOT="${SYSROOT}" "${SRC}/apout/apout" "${HELLO_DIR}/hello.${magic}")" \
      || die "hello.${magic}: nonzero exit under apout"
    [[ "${output}" == "${EXPECTED_OUTPUT}" ]] \
      || die "hello.${magic}: unexpected output under apout: ${output}"
    echo "apout hello.${magic}: ${output}"
  done
}

stage_run_guest() {
  command -v pdp11 >/dev/null || die "pdp11 not found: install simh"
  python3 -I "${REPO}/scripts/guest.py" run "${IMAGES}" "${EXPECTED_OUTPUT}" \
    "${HELLO_DIR}/hello.0410" "${HELLO_DIR}/hello.0411"
}

# Fail before a stage runs if it uses a machine setting that is empty. A stage
# uses a setting if its body names it.
check_stage_settings() {
  local -r stage="$1"
  local body
  body="$(declare -f "stage_${stage}")"
  if [[ "${body}" =~ HARDWARE_HOST[^S] && -z "${HARDWARE_HOST}" ]]; then
    die "stage ${stage} needs PDP11_HOST"
  fi
  if [[ "${body}" == *HARDWARE_HOSTS* && -z "${HARDWARE_HOSTS}" ]]; then
    die "stage ${stage} needs PDP11_HOSTS"
  fi
}

run_stage() {
  local -r stage="$1"
  echo "=== ${stage}"
  "stage_${stage}"
  mkdir -p "${BUILD}"
  touch "${BUILD}/.done-${stage}"
}

main() {
  local stage
  if (($# > 0)); then
    for stage in "$@"; do
      declare -F "stage_${stage}" >/dev/null || die "unknown stage: ${stage}"
      check_stage_settings "${stage}"
    done
    for stage in "$@"; do
      run_stage "${stage}"
    done
    return 0
  fi
  for stage in "${ALL_STAGES[@]}"; do
    if [[ -e "${BUILD}/.done-${stage}" ]]; then
      echo "=== ${stage}: already done"
    else
      run_stage "${stage}"
    fi
  done
}

main "$@"
