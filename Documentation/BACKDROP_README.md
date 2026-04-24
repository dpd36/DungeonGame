#  BACKDROP_README.md
### Authoritative Specification for Backdrop Stack System (Multi-Layer Parallax)

---

##  Overview

A **Backdrop Stack** defines a reusable, multi-layer parallax background rendered in camera space.  
Backdrops are consumed by **SystemLoader**, stored in `BackdropRegistry`, and used by:

- Global scene rendering  
- WorldGrid backdrop resolution  
- Camera-relative background composition  
- Pre-tilemap rendering pipeline  

Backdrops are **not chunk-owned** and are fully scene-level.

Backdrops contain **no gameplay data**, **no chunk references**, and **no entity logic**.  
They define only visual layering and parallax behavior.

All backdrops are resolved via a **numeric backdropId** that maps into:


Assets/Data/BackdropRegistry.json


---

##  Backdrop JSON Schema (Authoritative)

```jsonc
{
  "102001": {
    "name": "forest_stack_01",

    "layers": [
      {
        "texture": "forest_far_01.png",
        "mode": "cover",
        "parallaxX": 0.10,
        "parallaxY": 0.05,
        "overscan": 1.2
      },
      {
        "texture": "forest_mid_01.png",
        "mode": "tile_x",
        "parallaxX": 0.25,
        "parallaxY": 0.10
      },
      {
        "texture": "forest_near_01.png",
        "mode": "tile_x",
        "parallaxX": 0.50,
        "parallaxY": 0.15
      }
    ]
  }
}
Backdrop ID Format (BTTTLL)

Backdrop IDs follow a structured numeric format:

B TTT LL
| |   |
| |   └── Layer variant (01–99)
| └────── Theme (000–999)
└──────── Category (1 = fallback, 2 = biome, etc.)
Examples
ID	Meaning
102001	Forest backdrop
103001	Desert backdrop
104001	Cave backdrop
Layer Rules

Each layer must:

Reference a valid texture
Specify a valid mode
Define parallaxX and parallaxY
Include overscan only when using cover mode
Be ordered from far → near

Example:

"layers": [
  {
    "texture": "forest_far_01.png",
    "mode": "cover",
    "parallaxX": 0.1,
    "parallaxY": 0.05,
    "overscan": 1.2
  }
]
Render Modes

Backdrop layers support the following render modes:

cover
Fills entire gameplay viewport
Maintains aspect ratio
Uses overscan to prevent edge gaps
tile_x
Repeats horizontally
Scales vertically to viewport
Used for mid/near environmental layers
tile_xy
Repeats both horizontally and vertically
Used for sky patterns or abstract backgrounds
Rendering Order

Layers are rendered in array order:

[ far → mid → near ]
Earlier layers render farther away
Later layers render in front
Rendering Pipeline

Backdrop rendering occurs before all gameplay visuals:

BackdropRenderer.RenderGlobal()
↓
TileRenderer.RenderTileLayer()
↓
RendererSystem (entities)
Design Principles

This system ensures:

No dependency on chunk dimensions
Infinite scrolling backgrounds
Reusable visual assets
Proper parallax depth simulation
Clean separation of concerns
Validation Rules

SystemLoader will reject backdrops that violate:

Missing layers
Empty layer arrays
Invalid render modes
Missing textures
Duplicate backdrop IDs
Minimal Valid Backdrop Example
{
  "102001": {
    "name": "minimal_backdrop",
    "layers": [
      {
        "texture": "sky.png",
        "mode": "cover",
        "parallaxX": 0.0,
        "parallaxY": 0.0,
        "overscan": 1.1
      }
    ]
  }
}
File Location

All backdrop definitions must live in:

Assets/Data/BackdropRegistry.json

SystemLoader will load this file at startup and validate all entries.

Versioning Notes

This system replaces the old approach of:

Chunk-owned backgrounds
Hardcoded skyboxes
Static non-parallax images

All backgrounds must now be defined as:

"backdropId": <number>

Resolved through:

WorldGrid.globalBackdropId