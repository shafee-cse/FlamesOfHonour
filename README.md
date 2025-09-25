# ⚔️ Games of Honour  

A side-scrolling **2D action-adventure game** built with **C++ and iGraphics**, featuring smooth animations, dynamic level transitions, double-jump mechanics, bullet trails, muzzle flashes, particle effects, enemy waves, and an epic **animated demon boss fight** with multiple attack patterns and fire projectiles.  

---

## 🎮 Features  

- **Three Gameplay States**  
  - **Level 1** → Collect power orbs for points.  
  - **Level 2** → Enemy combat unlocked. Use guns to shoot enemies.  
  - **Level 3** → Face the Demon Boss with multiple attacks.  

- **Ninja Core Mechanics**  
  - Run animations with frame cycling.  
  - Single + Double Jump.  
  - Shooting system with bullet trails, muzzle flashes, and impact effects.  
  - Health system with invulnerability frames.  

- **Enemy & Boss System**  
  - Enemies spawn with scaling difficulty.  
  - Demon Boss has walking, attacking, hurt, and death animations.  
  - Attack types: Charge, Jump, Slam, Fireball projectiles.  
  - Boss health bar + animation states.  

- **Effects & Sound**  
  - Bullet glow + trails.  
  - Particle impact effects.  
  - Orb collection sparkles.  
  - Background music per level.  
  - Gunfire + Orb collection + Boss fight SFX.  

- **Menus & Transitions**  
  - Loading Screen, Main Menu, Instructions, About Us.  
  - Level transition loading screens with progress bar.  
  - Game Over screen with restart options.  

---

## 🖼️ Screens  

- **Main Menu** → Start, Instructions, About Us, Exit.  
- **Level 1** → Collect power orbs.  
- **Level 2** → Defeat enemies with shooting mechanics.  
- **Level 3** → Epic Boss Fight.  
- **Game Over** → Replay or return to menu.  

---

## ⚡ Requirements  

- **OS**: Windows (WinAPI + PlaySound dependency).  
- **Compiler**: MSVC / Code::Blocks with MinGW.  
- **Graphics Library**: [iGraphics](https://github.com/eykhen/igraphics).  
- **Dependencies**:  
  - `windows.h`  
  - `mmsystem.h` (for sound, link `winmm.lib`)  

---

## 🛠️ Setup & Build  

1. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/games-of-honour.git
   cd games-of-honour
