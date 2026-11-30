# Introduce a new journal format

Every format shipped by Gyldan needs a tested route to the current format,
including alpha formats. A new step can convert the last format to the next
one. Older formats may reach the target through a tested chain.

| Change | Evidence to include in the release |
| --- | --- |
| Journal framing or logical records change | Record the source and target versions in the compatibility matrix. Include any new conversion step and a fixture produced by each shipped source version. |
| The old format omitted information | Document the deterministic reconstruction rule. For map positions, preserve the values and state the chosen starting order. |
| Normal open meets the old format | Verify that open reports upgrade required and points to the tool before changing catalog files. Distinguish unknown formats and damaged input. |
| The converter writes the new format | Verify that it preserves recorded history, values and branch relationships, writes a complete journal-only destination, and leaves the original available after success or interruption. |
| The new runtime opens the output | Verify ordinary writable recovery and that `--rebuild-segments` prepares every handle for immediate read-only access. Rebuild again from the same journals and check historical reads and new writes. |

Release the format change together with the converter, the compatibility
matrix, and the [operator guide](../operations/journal-upgrades.md). The guide
for that release gives the exact tool invocation, supported formats, and
observable changes after conversion. Legacy decoding belongs to the separate
upgrade tool. Normal recovery reads the converted journals.
