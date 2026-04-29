# Dungeon Game

## Sprint 3 Contributions

---

- **Dayton Deatherage:** During sprint 3, I implemented a full enemy and AI system overhaul, including the skeleton enemy, modular AI components, and a refactored AISystem with universal AI support. I also developed and refined combat systems**, including hitboxes, knockback, attack timing, and the full death pipeline, while improving collision handling through separation logic, push-aside mechanics, and X-axis resolution. In addition, I built a complete lighting system, including the runtime lightmap, light sources, rendering integration, torches, and a debug overlay. I enhanced visual systems with parallax backgrounds, tileset updates, and asset tuning, and contributed to overall engine stability by fixing crashes and ensuring consistent behavior following the ECS migration.

  - Jira Task: SCRUM-308: Implement Skeleton Enemy in the Engine
    - [SCRUM-308](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-308), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-308-implement-skeleton-enemy-in-th)

  - Jira Task: SCRUM-309: Add Knockback Animation State Triggered by Combat
    - [SCRUM-309](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-309), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-309-add-knockback-animation-state-)

  - Jira Task: SCRUM-310: Add Skeleton Combat Hitboxes
    - [SCRUM-310](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-310), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-310-add-skeleton-combat-hitboxes)

  - Jira Task: SCRUM-311: Implement Skeleton Behavior Tree
    - [SCRUM-311](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-311), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-311-implement-skeleton-behavior-tr)

  - Jira Task: SCRUM-315: Implement AIMemoryComponent
    - [SCRUM-315](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-315), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-315-implement-aimemorycomponent)

  - Jira Task: SCRUM-316: Implement AIBlockComponent
    - [SCRUM-316](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-316), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-316-implement-aiblockcomponent)

  - Jira Task: SCRUM-317: Implement AIRangedComponent
    - [SCRUM-317](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-317), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-317-implement-airangedcomponent)

  - Jira Task: SCRUM-318: Implement AIJumpComponent
    - [SCRUM-318](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-318), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-318-implement-aijumpcomponent)

  - Jira Task: SCRUM-319: Implement MovementModeComponent (Flying / Hovering)
    - [SCRUM-319](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-319), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-319-implement-movementmodecomponen)

  - Jira Task: SCRUM-320: Update AISystem to Use New Components
    - [SCRUM-320](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-320), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-320-update-aisystem-to-use-new-com)

  - Jira Task: SCRUM-321: Migrate Goblin to Universal AI
    - [SCRUM-321](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-321), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-321-migrate-goblin-to-universal-ai)

  - Jira Task: SCRUM-322: Migrate Skeleton to Universal AI
    - [SCRUM-322](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-322), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-322-migrate-skeleton-to-universal-)

  - Jira Task: SCRUM-323: Update AnimationSystem to Read AIState
    - [SCRUM-323](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-323), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-328-aisystem-refactor-into-dedicat)

  - Jira Task: SCRUM-324: Update MonsterFactory for AI 2.0
    - [SCRUM-324](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-324), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-324-update-monsterfactory-for-ai-2)

  - Jira Task: SCRUM-326: AI Drop‑Down Navigation Component
    - [SCRUM-326](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-326), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-326-ai-drop%E2%80%91down-navigation-compon)

  - Jira Task: SCRUM-327: Block Timing & Animation Readability Pass
    - [SCRUM-327](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-327), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-327-block-timing-animation-readabi)

  - Jira Task: SCRUM-328: AISystem Refactor Into Dedicated Subsystems
    - [SCRUM-328](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-328), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-328-aisystem-refactor-into-dedicat)

  - Jira Task: SCRUM-217: Create Per‑Biome Tileset Data (PNG + Chunk Templates)
    - [SCRUM-217](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-217), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-217-create-per%E2%80%91biome-tileset-data-)

  - Jira Task: SCRUM-298: Rearrange cave tile set png to more closely follow desert and forest
    - [SCRUM-298](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-298), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/src/SCRUM-298-rearrange-cave-tile-set-png-to/)

  - Jira Task: SCRUM-197: Fix Player–Monster Collision to Resolve Only on X‑Axis
    - [SCRUM-197](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-197), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-197-fix-player%E2%80%93monster-collision-t)

  - Jira Task: SCRUM-223: Fix Player Attack System (Hitbox/Timing/Collision Integration)
    - [SCRUM-223](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-223), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-223-fix-player-attack-system-hitbo)

  - Jira Task: SCRUM-199: Implement Full Death Pipeline (CorpseSystem + Death Animations)
    - [SCRUM-199](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-199), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-199-implement-full-death-pipeline-)

  - Jira Task: SCRUM-191: Document and fix any crashes, infinite loops, or inconsistent outputs post ECS migration
    - [SCRUM-191](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-191), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-191-document-and-fix-any-crashes-i)

  - Jira Task: SCRUM-331: Implement AI enemy separation system to prevent stacking and pushing
    - [SCRUM-331](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-331), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-331-implement-ai-enemy-separation-)

  - Jira Task: SCRUM-337: Add Lighting Debug Overlay
    - [SCRUM-337](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-337), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-337-add-lighting-debug-overlay)

  - Jira Task: SCRUM-336: Add Static Torch Entity Support
    - [SCRUM-336](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-336), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-336-add-static-torch-entity-suppor)

  - Jira Task: SCRUM-231: Add Player Torch Light
    - [SCRUM-231](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-231), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-231-add-player-torch-light)

  - Jira Task: SCRUM-230: Apply Lightmap Values During Tile Rendering
    - [SCRUM-230](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-230), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-230-apply-lightmap-values-during-t)

  - Jira Task: SCRUM-221: Implement LightingSystem to Populate Lightmap
    - [SCRUM-221](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-221), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-221-implement-lightingsystem-to-po)

  - Jira Task: SCRUM-220: Add LightSourceComponent
    - [SCRUM-220](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-220), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-220-add-lightsourcecomponent)

  - Jira Task: SCRUM-219: Add Runtime Lightmap Grid
    - [SCRUM-219](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-219), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-219-add-runtime-lightmap-grid)

  - Jira Task: SCRUM-344: Update assets for backdrop & visual tuning
    - [SCRUM-344](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-344), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-344-update-assets-for-backdrop)

  - Jira Task: SCRUM-214: Layered parallax backdrop system
    - [SCRUM-214](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-214), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-214-add-per-chunk-or-layered-backg)

  - Jira Task: SCRUM-224: Implement Mass‑Based Horizontal Push‑Aside When Entities Fall Onto Each Other
    - [SCRUM-224](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-224), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-224-implement-mass%E2%80%91based-horizonta)

  - Jira Task: SCRUM-345: Implement Mass‑Based Horizontal Push‑Aside When Entities Fall Onto Each Other
    - [SCRUM-345](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-345), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-345-fix-tile-edge-collision-inaccu)

  - Jira Task: SCRUM-347: Implement HUD v1 player health bar
    - [SCRUM-347](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-347), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-347-implement-hud-v1-player-health)

  - Jira Task: SCRUM-349: Implement Enemy Loot Drops Using Data-Driven Drop Tables
    - [SCRUM-349](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-348), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-349-implement-enemy-loot-drops-usi)

  - Jira Task: SCRUM-348: Implement player inventory, pickup collection, and potion use foundation
    - [SCRUM-348](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-349), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-348-implement-player-inventory-pic)

  - Jira Task: SCRUM-351: Add Potion Tier Items and Tiered Healing Drops
    - [SCRUM-351](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-351), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-351-add-potion-tier-items-and-tier)

  - Jira Task: SCRUM-350: Support Loot Quantity Overrides on Spawned Pickups
    - [SCRUM-351](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-350), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-350-support-loot-quantity-override)

  - Jira Task: SCRUM-353: Add Inventory Potion Selection and Targeted Use
    - [SCRUM-353](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-353), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-353-add-inventory-potion-selection)

  - Jira Task: SCRUM-352: Implement Inventory Screen for Viewing Gold and Potions
    - [SCRUM-352](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-352), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-352-scrum-359-implement-inventory-)

  - Jira Task: SCRUM-354: Add Inventory Slot Grid and Item Icon Presentation
    - [SCRUM-354](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-354), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-354-add-inventory-slot-grid-and-it)

  - Jira Task: SCRUM-355: Enemy Stacking With Soft AI Separation System
    - [SCRUM-355](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-355), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-355-enemy-stacking-with-soft-ai-se)

  - Jira Task: SCRUM-357: Polish: remove one entity
    - [SCRUM-357](https://cs3398-io-s26.atlassian.net/jira/software/projects/SCRUM/boards/1?selectedIssue=SCRUM-357), [Bitbucket](https://bitbucket.org/cs3398-io-s26/dungeongame/branch/SCRUM-357-polish-remove-one-entity)

    ---
