# Aimlabs (MINIX 3 Edition) — Low-Level Aim Trainer in C

An interactive, retro-inspired 2D aim-training game built from scratch in **C** for the **MINIX 3** operating system, developed as the final project for the Computer Laboratory (LCOM) course at FEUP.

## Overview
Built without high-level game engines or standard graphics libraries, **Aimlabs** interfaces directly with PC hardware components through custom device drivers and an interrupt-driven event loop. Players have **60 seconds** per round to hit targets, build hit streaks, and beat independent high scores across multiple game modes and difficulty levels.

## Key Gameplay Features
- **3 Distinct Game Modes:**
  - **Normal:** Stationary targets spawning dynamically across the screen.
  - **Moving:** Targets moving in straight trajectories to test tracking skills.
  - **Matching:** Color-coded targets and crosshair requiring quick visual decision-making before firing.
- **3 Difficulty Tiers (Easy, Normal, Hard):** Dynamically scales target count and movement velocity.
- **Dynamic Scoring & UX Polish:**
  - Scoring algorithm driven by consecutive **hit streaks** and target longevity bonuses.
  - Progressive **fade-in system** for target spawning and **custom text rendering engine** for crisp HUD/menu transitions.
  - Independent high-score leaderboards per mode/difficulty, pause state, and post-round accuracy/miss analytics.

## System Architecture & Hardware Integration
The project follows a layered architecture (`proj.c` event loop $\rightarrow$ State Machine in `game.c` $\rightarrow$ Render Layer $\rightarrow$ Double-Buffered Video Layer) integrating all 5 hardware peripherals:
- **Mouse (`i8042`):** Real-time crosshair tracking and click hit-detection.
- **Timer (`i8254`):** Frame rate synchronization, smooth animations, and 60-second round countdowns.
- **Real-Time Clock (RTC):** Displays live system clock on the HUD and seeds the RNG for target spawning.
- **Keyboard (`i8042`):** Menu navigation and pause/confirmation shortcuts.
- **Video Card (`VBE`):** Pixel-level drawing with **Double Buffering** to prevent screen tearing during high-intensity rounds.

## Documentation & Team
- 📄 [Technical Report (PDF)](docs/Report_2LEIC06_4.pdf)
- **Developed by:** Rita Alves, Guilherme Pinho, Nuno Carvalho, and Nuno Sousa (FEUP)
