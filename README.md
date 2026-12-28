# astiamod-sysfs

`sysfs.km` exposes registered Astia sysvars through a read/write filesystem.

The registry name `proc.max_threads` is presented as `/proc/max_threads`.
Scalar values use decimal text, booleans accept `0`, `1`, `false`, and `true`,
and strings are copied directly. Registered uid, gid, and mode metadata controls
the node metadata and access checks.

Build the module against a kernel checkout:

```sh
ASTIA_KERNEL_SOURCE_DIR=../astiakrn ./build.sh
```

Run host tests with:

```sh
tests/host.sh
```

The kernel must provide `astia::sysvars::all()`, available in the companion
astiakrn change that adds range based sysvar enumeration.
