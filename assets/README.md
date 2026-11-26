# assets/

Models, textures and other files your samples load. Everything here is copied
to `<build>/data/` at build time, keeping its sub-folders, so
`assets/textures/brick.png` is read at runtime from `data/textures/brick.png`
(`core::DataRoot() / "data/textures/brick.png"`).
