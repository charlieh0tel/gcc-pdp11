# shellcheck shell=bash
# Stages that run gcc.c-torture/execute on a real machine or SIMH. Sourced by build.sh.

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

# Run the same tests on SIMH, in a scratch copy of the kit image.
stage_torture_simh() {
  local -r image="${BUILD}/torture-simh"
  make_simh_scratch "${image}"
  run_torture torture-simh harness simhserver serve \
    "${image}"
}
