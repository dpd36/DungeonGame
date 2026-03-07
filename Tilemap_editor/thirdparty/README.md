# Third‑Party Dependencies

This directory contains external, vendor‑supplied libraries used by the Tilemap Editor.

## nlohmann/json

- **Type:** Header‑only JSON library for C++
- **Source:** https://github.com/nlohmann/json
- **Version:** Single‑header `json.hpp` from `single_include/nlohmann/json.hpp`
- **Usage:** Provides JSON serialization for editor settings.
- **License:** MIT License (included in upstream repository)

### Directory Layout

```
thirdparty/
└── json/
└── json.hpp
```


### CMake Integration

The editor target includes this directory:

```cmake
target_include_directories(TilemapEditor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/json
)
```
No linking is required because the library is header‑only.

---

