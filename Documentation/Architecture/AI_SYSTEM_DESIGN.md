# AI System Design
Author: Conan & Team  
Status: Draft for Sprint 4  
Purpose: Define a universal, data‑driven AI architecture for all monsters.

---

## 1. Overview

The AI system governs enemy behavior in a deterministic, data‑driven way.  
All monsters — melee, ranged, flying, jumping, blocking, elite variants — use the **same universal AI system**, with differences expressed through **components and JSON data**, not custom C++ behavior trees.

This replaces monster‑specific logic (e.g., SkeletonBehaviorTree.cpp) with a unified, extensible architecture.

---

## 2. Core Principles

### • Universal
One AI system handles all monsters.  
No monster‑specific behavior trees in C++.

### • Data‑Driven
Behavior differences come from JSON:

- vision radius  
- attack ranges  
- movement mode (grounded, flying, hovering)  
- canBlock, canJump, canShoot  
- aggression level  
- patrol routes  
- flee/disengage thresholds  

### • Deterministic
No randomness in decision logic.  
All decisions based on component data.

### • Modular
Each behavior (Attack, Chase, Block, RangedAttack, Jump, Flee, etc.) is a reusable “action node.”

---

## 3. Required Components

### 3.1 AIStateComponent
Represents the monster’s current behavior.

```
Idle
Patrol
Alerted
Chase
MeleeAttack
RangedAttack
Block
Knockback
Flee
Dead
```


### 3.2 AIVisionComponent
Controls detection.

- radius  
- loseSightTime  
- loseSightTimer  

### 3.3 AIMemoryComponent (NEW)
Allows monsters to remember the player.

- alerted  
- lastKnownX, lastKnownY  
- timeSinceLastSeen  
- maxMemoryTime  

### 3.4 AITargetComponent
Stores the current target entity.

### 3.5 AIPatrolComponent
Waypoints + patrol timing.

### 3.6 AIBlockComponent (NEW)
For shield‑using monsters.

- canBlock  
- blockChance  
- blockCooldown  
- blockDuration  
- minReactionTime  

### 3.7 AIRangedComponent (NEW)
For archers, mages, spitters.

- canShoot  
- minRange  
- maxRange  
- fireCooldown  
- projectileType  

### 3.8 AIJumpComponent (NEW)
For monsters that can jump gaps or platforms.

- canJump  
- jumpCooldown  
- minGapWidth  
- maxGapWidth  

### 3.9 MovementModeComponent (NEW)
Defines movement type.

```
Grounded
Flying
Hovering
```


---

## 4. Behavior Flow (Universal)

### Root Selector (highest → lowest priority)

1. **Dead**  
2. **Knockback**  
3. **Block** (if canBlock)  
4. **MeleeAttack** (if in melee range)  
5. **RangedAttack** (if in ranged window)  
6. **Chase** (if alerted or sees player)  
7. **Alerted** (move to lastKnownPos)  
8. **Patrol**  
9. **Idle**

This replaces SkeletonBehaviorTree and Goblin‑specific logic.

---

## 5. Vision + Memory

### When player is seen:
- update lastKnownX/Y  
- reset loseSightTimer  
- set alerted = true  
- transition to Chase  

### When LOS breaks:
- continue moving toward lastKnownPos  
- if timeSinceLastSeen > maxMemoryTime → transition to Flee or Idle  

This prevents “instant forgetting.”

---

## 6. Blocking Behavior

Monsters with shields:

- detect incoming attack  
- check facing direction  
- roll blockChance  
- enter Block state  
- reduce or nullify damage  
- play block animation  
- disable movement during block  

---

## 7. Jumping Monsters

Monsters with AIJumpComponent:

- detect gaps or ledges  
- if canJump and gapWidth within range → jump  
- use MovementStats.jumpImpulse  

---

## 8. Flying Monsters

MovementMode = Flying:

- ignore tile grounding  
- move directly toward player in 2D  
- no jump logic  
- no fall logic  

---

## 9. Ranged Monsters

AIRangedComponent:

- maintain distance window  
- fire projectile when cooldown ready  
- use SpawnConductor to create projectile entity  

---

## 10. Animation Integration

AnimationSystem reads:

- AIState  
- Facing  
- MovementMode  
- CombatStats timers  

No monster‑specific animation code.

---

## 11. Extensibility

Future monsters (archers, elite skeletons, bats, mages) require:

- JSON config  
- Components  
- No new C++ behavior trees  

---

## 12. Summary

This design unifies all monster behavior under a single, deterministic, data‑driven AI system.  
It eliminates monster‑specific behavior trees and ensures long‑term scalability.

