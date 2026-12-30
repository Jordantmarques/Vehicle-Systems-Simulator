# Vendored third-party files (design mockup only)

| File | Library | Version | Source URL (downloaded 2026-12-29) | SHA-256 | License |
|---|---|---|---|---|---|
| three-r147/three.min.js | three.js | 0.147.0 (r147) | https://unpkg.com/three@0.147.0/build/three.min.js | f34446bf875b5fb0dcd93819ffe1d9e182d46634ee855f5d904c6c4ac7cdbc95 | MIT |
| three-r147/GLTFLoader.js | three.js examples | 0.147.0 | https://unpkg.com/three@0.147.0/examples/js/loaders/GLTFLoader.js | b2edda923572c73e6b30b139756d182c87e2c34d022845c6e067a9a0a9544e01 | MIT |
| three-r147/RoomEnvironment.js | three.js examples | 0.147.0 | https://unpkg.com/three@0.147.0/examples/js/environments/RoomEnvironment.js | 251b4e779abb5b432f99a326878fe239747c1fe55f390933085fc3deb20d2cea | MIT |
| three-r147/LICENSE | three.js | 0.147.0 | https://unpkg.com/three@0.147.0/LICENSE | fbf3943930dacbf56aabb8dc5d816440bd16aa6f4cc78ddbdf12106ee1807832 | MIT text |
| three-r147/package.json | three.js | 0.147.0 | https://unpkg.com/three@0.147.0/package.json | 5edd88fd42fb1d880bb49db2b092b91d6ff2b5cc0bfa14ce24b34294f2f06cfc | (provenance only) |

- **Why r147**: the mockup must open from `file://` with no server and no network. Browsers refuse ES-module imports from `file://`. r147 is the last release that ships the classic (non-module) `build/three.min.js` and `examples/js/*` files, which load with plain `<script>` tags.
- The application itself (Godot, contract C2 §1) does not use three.js. This is a design mockup dependency only.
- No runtime network access: the URLs in these files appear only in comments.
- Copyright © 2010-2022 three.js authors, MIT License (see three-r147/LICENSE).
