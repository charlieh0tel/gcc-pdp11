# shellcheck shell=bash
# Stages that test calls between GCC and native cc code. Sourced by build.sh.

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

stage_abi_hardware() {
  local -r files=("${BUILD}"/abi/abi.*-*.04*)
  local -r native="${BUILD}/abi/native/abi.native"
  remote put "${HARDWARE_HOST}" "${REMOTE_DIR}" "${files[@]}"
  remote run "${HARDWARE_HOST}" "${REMOTE_DIR}" "abi: ok" "${native}" "${files[@]}"
}

# SIMH uploads go over the console, so this runs only the -O1 0410 builds and
# the native baseline.
stage_abi_guest() {
  local -r image="${BUILD}/guest-simh"
  make_simh_scratch "${image}"
  python3 -I "${REPO}/scripts/guest.py" run "${image}" "abi: ok" \
    "${BUILD}"/abi/abi.*-O1.0410 "${BUILD}/abi/abi.native-native.0410"
}
