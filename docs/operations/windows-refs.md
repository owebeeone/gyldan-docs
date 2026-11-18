# Creating a database on Windows ReFS

Gyldan takes the strongest synchronization path its platform adapter supports
and checks the result. Crash survival still depends on the operating system,
filesystem, drivers and storage honoring the relevant flush contract. Gyldan
does not promise that a database will survive every crash or power loss on any
platform. Tests can catch failures in the configurations exercised. The scope
of each flush comes from the platform's documented behavior.

## Fresh creation on ReFS

Strict creation refuses fresh creation on ReFS. A database has to remain
reachable by name. That requires synchronizing the entries for `.gyldan` and
any newly created ancestors. We have not found a Microsoft-documented ReFS
operation that promises to persist those entries when the call returns.
Microsoft documents that other filesystems can report success without the
directory persistence step that NTFS performs. [Microsoft filesystem behavior, note 80](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fsa/4e3695bd-7574-4f24-a223-b4679c065b63)

In builds with the ReFS creation option, request it explicitly:

```sh
gyldan-shared --catalog ./data create library --allow-best-effort-directory-creation
```

Gyldan flushes the affected directories after creating the path, creates and
flushes the database files as usual, then flushes the catalog and affected
parents again. A successful fallback reports that directory persistence is
unconfirmed. The API exposes `database.creation_warnings` when creation was
requested with `directory_durability="allow_best_effort"`. The CLI prints the
warning to stderr unless `--quiet-warnings` is supplied. Errors still surface.

The option uses the supported durable route when available. On that route
there is no ReFS warning. If the final directory flush fails, the catalog may
already contain the database. Check it before retrying.

After a crash or power loss, the new directory entries could be missing and
the database could be unreachable. Successful flushes, normal reopening and
passing crash tests leave that uncertainty in place.

## Synchronization by platform

- **Windows, local NTFS.** Gyldan opens and verifies each affected parent
  directory, then calls `FlushFileBuffers` on the directory handle. Microsoft's
  NTFS behavior covers persistence of the directory structure. This relies on
  the storage honoring the flush. [Windows flush API](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers) · [Microsoft directory flush specification](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fsa/0de7dc40-9627-437e-a4df-c4696cdc3d02) · [Product note 80](https://learn.microsoft.com/en-us/openspecs/windows_protocols/ms-fsa/4e3695bd-7574-4f24-a223-b4679c065b63)
- **Linux.** Gyldan calls `fsync` on files for their contents and associated
  metadata, and on containing directories for newly published names. For a
  new directory chain, it synchronizes parents from the deepest to the
  shallowest. Linux documents both the directory step and the block layer's
  cache flush behavior. [Linux fsync manual](https://man7.org/linux/man-pages/man2/fsync.2.html) · [Linux kernel cache flush contract](https://www.kernel.org/doc/html/latest/block/writeback_cache_control.html)
- **macOS.** Gyldan tries `F_FULLFSYNC`, which also asks the drive to flush its
  cache. When that operation is unsupported, Gyldan can fall back to `fsync`.
  Apple documents that ordinary `fsync` can leave writes in the drive cache.
  [Apple fsync manual](https://developer.apple.com/library/archive/documentation/System/Conceptual/ManPages_iPhoneOS/man2/fsync.2.html)

BSD systems have their own documented behavior. For example, NetBSD documents
that plain `fsync` can leave writes in the device's cache and describes a
separate option for flushing that cache. [NetBSD fsync manual](https://man.netbsd.org/fsync.2)
