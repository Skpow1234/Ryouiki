# Ryouiki - Relations

## Place in the stack

```text
apps / Toi / Ishidatami
           │
        Ryouiki   ← you are here
           │
        Chakai   (message routing)
```

| May depend on | Must not |
|---------------|----------|
| Chakai message types / app conventions | Kuchi; raw console; Irodori (optional only if you draw debug overlays later) |

---

## Relation to other packages

| Package | Relationship |
|---------|----------------|
| **Chakai** | Routes msgs using focus/hit |
| **Ishidatami** | Registers one region per interactive stone |
| **Toi** | Fields as regions |
| **Kuchi** | May emit mouse events upward; Ryouiki does not call it |
| **Todomari** | Optional animated focus cue later |
