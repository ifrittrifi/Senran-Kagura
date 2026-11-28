# OBJ archives

All OBJ export ZIP files are kept together in this directory.
Each archive represents one export group; groups are not mixed.

## Standard archive creation profile

Every archive is rebuilt from its extracted original members using
the same command profile: ZIP format, maximum DEFLATE compression
level 9, no extra filesystem attributes (-X), and all member files
stored at the archive root (no enclosing folder).

Each archive is tested with unzip -t. The rebuilt archive is
extracted again and compared recursively against the pre-build
extraction before it replaces the previous ZIP.

SHA256SUMS.txt contains SHA-256 checksums for all ZIP files.

## Archive groups

- bg00_block4_5_mesh_exports.zip
- field_model_obj_exports.zip
- bg00_block4_5_uv_diagnostics.zip

Do not commit loose OBJ files or mix unrelated groups.
