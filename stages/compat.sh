# shellcheck shell=bash
# Stages that build and test libcompat.a, its drivers, and overlays. Sourced by
# build.sh.

# Members of libcompat.a, in archive order. Those with floating point reference
# fltused, so they come before fltfmt, which defines it. GNU ld walks the archive
# in order, pulling each member that defines a symbol still undefined, and walks
# again until nothing is pulled. So a program with no fltused reference pulls vfmt
# and then, later in the same walk, nofltfmt for __fmt_float, before a second walk
# could reach fltfmt. Each engine comes after its callers, so that it is pulled in
# the same walk.
readonly COMPAT_MEMBERS=(math strtod difftime fltfmt err vfprintf vsnprintf
  vfmt scanf vscan nofltfmt alloc asprintf assert bsearch calloc dirent exit
  getline libgen locale memccpy memchr memcmp memcpy memset environ setjmp
  stdio stdlib strcmp string strncmp strsignal strtoll termios time unistd
  wchar wctype wrap)
# Members that return to their caller after calling a function pointer, so they
# need csv frames to restore the caller's overlay.
readonly COMPAT_CSV_MEMBERS=(bsearch)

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
${SYSROOT}/lib/crt0.o

*endfile:


*link:
-z -L${compat_dir} -L${SYSROOT}/cross

*link_gcc_c_sequence:
-lcompat -lc -lgcc -lc -lcompat
EOF
  cat > "${COMPAT_DRIVER}" << EOF
#!/bin/sh
exec "${cc}" -specs="${specs}" -nostdinc -isystem "${REPO}/compat/include" \
  -isystem "${gcc_include}" -idirafter "${SYSROOT}/usr/include" "\$@"
EOF
  cat > "${OVERLAY_DRIVER}" << EOF
#!/bin/sh
exec python3 -I "${REPO}/scripts/ovld.py" --cc "${COMPAT_DRIVER}" \
  --apout "${SRC}/apout/apout" --ld "${SYSROOT}/bin/ld" \
  --system-library "${compat_dir}" --system-library "${SYSROOT}/cross" \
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
+ %{!nostdinc:-nostdinc -isystem ${REPO}/compat/include -isystem ${gcc_include} -idirafter ${SYSROOT}/usr/include}

*startfile:
%{nostdinc:%{!shared:%{pg:gcrt0%O%s}%{!pg:%{p:mcrt0%O%s}%{!p:crt0%O%s}}}} %{!nostdinc:${SYSROOT}/lib/crt0.o}

*link:
+ %{!nostdinc:-z -L${compat_dir} -L${SYSROOT}/cross}

*link_gcc_c_sequence:
%{nostdinc:%G %{!nolibc:%L %G}} %{!nostdinc:-lcompat -lc -lgcc -lc -lcompat}
EOF
}

# Build the compat tests at each optimization level as 0410 and 0411, check which
# programs get real floating point output, and run the tests on a real machine.
stage_compat_test() {
  local -r test_dir="${BUILD}/compat/test"
  local -r source="${REPO}/test/compat"
  local -a files=()
  local level program
  rm -rf "${test_dir}"
  mkdir -p "${test_dir}"
  for program in compat compat_stdio; do
    for level in ${ABI_LEVELS}; do
      "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Werror -Wl,-n \
        -o "${test_dir}/${program}-${level}.0410" "${source}/${program}_test.c" -lm
      "${COMPAT_DRIVER}" "-${level}" -Wall -Wextra -Werror \
        -o "${test_dir}/${program}-${level}.0411" "${source}/${program}_test.c" -lm
      files+=("${test_dir}/${program}-${level}.0410"
        "${test_dir}/${program}-${level}.0411")
    done
  done
  "${COMPAT_DRIVER}" -Os -o "${test_dir}/nofloat" "${source}/compat_nofloat.c"
  "${COMPAT_DRIVER}" -Os -Wall -Wextra -Werror -o "${test_dir}/curses" \
    "${source}/compat_curses_test.c" -lcurses -ltermcap
  files+=("${test_dir}/curses")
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
