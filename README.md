KiCad PCB design for three-phase BLDC motor control, supporting Hall sensor feedback, back-EMF sensing, and Field-Oriented Control (FOC).

**Key components:**
- **STM32F405RGT6** — ARM Cortex-M4 microcontroller.
- **DRV8305** — three-phase motor gate driver.
- **E104-BT5005A** — Bluetooth communication module.

<img width="353" height="447" alt="Screenshot From 2026-12-13 17-37-29" src="https://github.com/user-attachments/assets/091c96f4-17c4-439e-91d3-3495e72eceed" />

Manufactured board:

<img width="312" height="384" alt="photo_5258249824396585393_y" src="https://github.com/user-attachments/assets/2740f8f4-572d-4928-8861-b0c90180fabf" />

<b>Software:</b>

Basic bring-up firmware for spinning a BLDC motor using Hall sensor feedback.
Motor control commands via UART3:
- `start` — starts the motor.
- `stop` — stops the motor.

