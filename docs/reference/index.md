# Reference

Application examples use YIDL-generated classes through `gyldan.ObjectHandle`.
Native Shared sessions supply the first-build Core Py provider through
`ObjectHandle(database.get_handle("main"))`; the captured provider baseline is
qualified. The separate reference provider remains useful when selected
explicitly. Check the source/evidence record for exact platform and
qualification boundaries, particularly the separately changing Windows creation path.

Lower-level NativeHandle scripting conveniences and CLI contracts remain
documented for reproducible scripts, alongside the generated-object interface.

- [Python API](python.md): generated ObjectHandle/Core Py contracts first, then native scripting and logging.
- [Python migration API](migrations.md): alpha proposals, reports, converters and transaction rules.
- [Graph queries and watches](active-queries.md): lenses, tracked evaluation, active UI queries and resume.
- [CLI reference](cli.md): generated command signatures, options and defaults.
- [C++ packages](cpp.md): exported targets, public headers and provider boundaries.
- [Values, keys, schema and errors](values-errors.md): kinds, transport and failure semantics.
- [Bytes values and queries](../tutorials/bytes-queries.md): declarations, comparison and substring behavior in the bytes-capable alpha.
- [Source revisions and evidence](sources.md): bundled inputs, owner validation and repository map.

Signatures and CLI options are generated from bundled committed sources;
source links go to each owner repository's `main` branch. The site does not fetch private sibling
repositories or load a native extension to generate its reference.
