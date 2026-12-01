# Archive a directory with COWAR

COWAR captures a directory tree in one self-contained `.cowar` file. It can save local disk space when creating or extracting a copy and reduce the bytes needed to transfer repeated or zero-filled data. A regular byte copy of the archive works after the original files are removed.

Gyldan wheels built with COWAR install the native `cowar` command in the Python environment's `bin` directory, or `Scripts\cowar.exe` on Windows. Activate that environment and run `cowar --help`. A standalone CMake installation also provides the executable in its install prefix's `bin` directory.

## Create, inspect and restore

From a directory containing a `project` subdirectory, run the following commands. Choose new names for the archive and the restored directory. Keep the archive outside the source tree.

```sh
cowar -cvf project.cowar --exclude '*.tmp' project
cowar -tf project.cowar
cowar --verify -f project.cowar
cowar -xvf project.cowar restored-project
```

Use `-C` to select the source or destination parent. Archive paths resolve from the invocation directory. Repeat `--exclude` to omit matching names. A pattern containing a slash matches the root-relative path. An excluded directory omits its subtree. Choose exclusions for a database carefully because reopening may require all its journals and segments.

The default archive page is 4 KiB. For a different layout, pass a creation option such as `--page-size 64K`. Readers use the recorded page size. Named, seekable archive files support listing, verification and extraction. The format is uncompressed.

## How local copies share storage

COWAR can clone aligned ranges from **several source files into a single archive**. It uses a compatible ReFS volume on Windows, reflink-enabled XFS or Btrfs on Linux. Source and destination must support the particular request on the same volume. Verification still reads bytes. Metadata, partial tails and ineligible ranges require writes. On restore the archive can supply cloneable ranges to multiple output files. Divergent writes may allocate new storage.

On APFS the public clone operation copies a whole file. COWAR assembles and restores a multi-file archive there by copying unique ranges. Cross-volume copies use the same fallback. In either case equal full pages share one archive payload after a byte comparison, and whole zero pages consume no payload. Verbose output reports cloned and copied payload bytes.

## Capturing Gyldan files

COWAR recognizes Gyldan journals, roots and segments by their validated common headers, including their database and unit IDs. Before copying a directory's children it acquires the existing unit writer locks for the included Gyldan files in that directory. It holds byte zero exclusively on each writer sidecar, the same byte a Gyldan writer needs. These locks remain held through capture, verification and flush. A busy or missing lock, an inaccessible sidecar or a changed unit causes capture to fail. The locks release on success and on error. Retry after the active writer finishes. Ordinary directories without Gyldan data need no application lock.

Discovery proceeds directory by directory. Newly created units, maintenance, file replacement and other programs can change the tree independently. A verified archive reconstructs its recorded bytes. To verify a database copy at a chosen logical state, capture a deliberately stable catalog, restore it to a new directory, then open its database by ID and read a known record. [Opening databases](opening-databases.md)

Restore uses a private staging directory and publishes under a new name. Review messages about metadata that the destination could not reproduce. Exit code 3 reports a completed operation with fidelity losses. Windows also prints a separate namespace durability notice after installation. Use `--exact` when incomplete metadata replay must refuse publication. [Recovery and backups](recovery-and-backups.md)
