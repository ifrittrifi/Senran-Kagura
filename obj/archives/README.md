# OBJ archives

All OBJ export archives are stored together in this directory.
Each ZIP is a separate logical export group; contents from different
groups are not merged.

## Naming convention

- bg00_block4_5_mesh_exports.zip
- field_model_obj_exports.zip
- bg00_block4_5_uv_diagnostics.zip

All files use the same standard ZIP format. Each archive is validated
with unzip -t. SHA256SUMS.txt contains checksums for every ZIP.

## Archive policy

- Keep one ZIP per export group.
- Do not commit loose OBJ files in this directory or its parent tree.
- Keep each group's report inside its corresponding ZIP when applicable.
- Verify integrity and checksums before removing source copies.
- Never mix different export groups into one ZIP.
