# Sources

`build.sh` and the stage files check every download against a SHA-256.

| Item     | Version                                    | Source                                                |
|----------|--------------------------------------------|-------------------------------------------------------|
| binutils | 2.47                                       | GNU mirror, GPG signature good                        |
| GCC      | 16.2.0                                     | GNU mirror, GPG signature good                        |
| GCC deps | GMP, MPFR, MPC, ISL in the GCC source tree | `contrib/download_prerequisites`, checksums good      |
| apout    | `DoctorWkt/Apout` commit `e469976`         | GitHub source archive                                 |
| 2.11BSD  | w11 `211bsd_rpset.tgz` (RP06, 2019)        | `retro11.de/data/oc_w11/oskits/`, patch level 447     |
| SIMH     | `simh` 3.8.1-6.3                           | Debian package                                        |
| kilo     | `antirez/kilo` commit `323d93b`            | GitHub source archive                                 |
| dash     | 0.5.13.5                                   | gondor.apana.org.au/~herbert/dash                     |
| oksh     | 7.9                                        | `ibara/oksh` GitHub release                           |
| smoosh   | `mgree/smoosh` commit `cc67dbe`            | GitHub source archive, `tests` directory only         |

- Patch level 457 headers: `dl/pl457/2.11BSD-pl457-usr-include.tar`, SHA-256
  `4fad8ade1b95494e7ac37b706d1470938faf77cd3221b29f9a9363183a8ad0ee`, from TUHS
  tape 457. All 253 `.h` files reachable through its `usr/include` match `pdp1183`
  by BSD `sum`. Against patch level 447, only `sys/mount.h` differs. Not
  downloaded: put the tar in `dl/pl457/`. Stage `sysroot_457` checks it and unpacks
  it into `sysroot-457`.
- Patch level 457 `crt0.o`, `libc.a`, `libm.a`, and `/bin/ld`: from `pdp1183`, or
  from `PDP11_457_DIR`. Stage `sysroot_457` checks their SHA-256.
