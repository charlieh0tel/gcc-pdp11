# Sources

`build.sh` and the stage files check every download against a SHA-256.

| Item     | Version                                    | Source                                                |
|----------|--------------------------------------------|-------------------------------------------------------|
| binutils | 2.47                                       | GNU mirror, GPG signature good                        |
| GCC      | 16.2.0                                     | GNU mirror, GPG signature good                        |
| GCC deps | GMP, MPFR, MPC, ISL in the GCC source tree | `contrib/download_prerequisites`, checksums good      |
| apout    | `DoctorWkt/Apout` commit `e469976`         | GitHub source archive                                 |
| SIMH     | Open SIMH, commit in `open-simh.commit`    | `build-simh.sh` from the `pdp11_stuff` release        |
| kilo     | `antirez/kilo` commit `323d93b`            | GitHub source archive                                 |
| dash     | 0.5.13.5                                   | gondor.apana.org.au/~herbert/dash                     |
| oksh     | 7.9                                        | `ibara/oksh` GitHub release                           |
| smoosh   | `mgree/smoosh` commit `cc67dbe`            | GitHub source archive, `tests` directory only         |

- Patch level 457 sysroot: `2.11BSD_patch457-r5-sysroot.tar.xz` from
  `charlieh0tel/pdp11_stuff` release `bsd-pl457-r5`, built from TUHS tape 457.
  SHA-256 `d1b8e6309156937ecd6e128f2f7cc7ab1bf5a684214248068582de19de067791`.
  Holds `bin/ld`, `lib/crt0.o`, `lib/libc.a`, `usr/lib/libm.a`, and 253 headers
  with symlinks followed. The four binaries and all 253 headers match `pdp1183`.
  Stage `sysroot` also checks the SHA-256 of the four binaries.
- Patch level 457 SIMH image: `2.11BSD_patch457-r5-default.ra92.xz` and `test.ini`
  from the same release, SHA-256
  `8e04e7bb43c3b70b20cbc27cde653ae797d24c827f2cad0285a076cfe6d9b4b3` and
  `7dce420c7b75ab2781cf0e0d8a9137cad2942daa793ac707e9b5ed8360b6dd70`. A 4 GB
  RA disk, 8388608 sectors. DEFAULT kernel, root with no password, accounts from
  the distribution only. Stage `image` unpacks it to `images/disk.ra92`. Stages
  `run_guest`, `abi_guest`, `torture_simh`, and `dash_smoosh` boot scratch copies
  on an 11/53 with `test/harness/simh-scratch.ini`, copied as `scratch.ini`.
- Open SIMH: `build-simh.sh` and `open-simh.commit` from the same release,
  SHA-256 `af1d67ef394d4b6bbcf86647c04f49998f62b2a6f8c07e30f498c6dafd1e8da6` and
  `02df02815cab54865a50257483911535a8bc94f28ea3a733d1f870db40a11db4`. The commit is
  `87eb7d5e96f9ce0ee6ac183e20160e5c486b0712`. Stage `simh` builds its `pdp11`
  into `tools/simh/pdp11`; `build.sh` passes the path to `scripts/guest.py` in
  `PDP11_SIMH`.
