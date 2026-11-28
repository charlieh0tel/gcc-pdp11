# shellcheck shell=bash
# Stages that build and test dash. Sourced by build.sh.

readonly DASH="dash-0.5.13.5"
readonly DASH_SHA256="40090101a2a491f13e901d3d48e90414f26634628b9bfff35ff540363c227a7d"
readonly SMOOSH_COMMIT="cc67dbe6a4953e51431997eac025b5e3f46c3d2d"
readonly SMOOSH_SHA256="3c666e8b986491728095232db41920d0f2b2d04bfa935b94077357a6755a20e0"
readonly SMOOSH_UTILS="argv fds getenv readdir"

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
    "${SYSROOT_457}/usr/include/sys/signal.h" | grep -vE 'SIG_|SIGSTKSZ|MINSIG' \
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
