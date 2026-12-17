# PA1BMA Morse Trainer

A language-lab style trainer for learning and practicing Morse code. This morsetrainer features training with words. Change the lists of 100 words (3, 5 or 7 characters) to the language you want and translate the menu. When making these lists of words, take care all characters are in. 
In the settings you can change the learning style to the well known Koch method.

I use VSCode and Platformio. One external library: bodmer/TFT_eSPI. Casing is designed for a 1.8 inch TFT SPI LCD color display as shown in the picture on this page.

## How It Works

1. Connect your **straight key**, **headphones**, and finally the **power supply**.
2. Set the headphone volume when prompted to start the session.
3. You will hear a Morse character while seeing it on the display.
4. Key the same character yourself at the exact speed you just heard.
5. **Feedback:**
   * If you make a mistake, a **red character** or a **red question mark** appears on the display, and you must repeat the character.
   * Once the character turns **green**, you move on to the next character.

## Hardware Overview

### Front Panel (left to right)
* **Headphone output:** Stereo connector (signal on tip and ring)
* **Volume control**
* **Selector knob**

### Rear Panel
* **Morse key input:** Contact between tip and sleeve
* **Power supply:** USB-C

## Settings

Press the **selector knob** to open the settings menu on the display.

| Word Mode (`'w'`) | Koch Mode (`'k'`) |
| :---: | :---: |
| ![Settings Word Mode](images/settings-word.png) | ![Settings Koch Mode](images/settings-koch.png) |

* **Navigation:** Move the selector left or right to scroll through the menu; press it to select an item or confirm a value.
* **Auto-exit:** After a short period of inactivity, the menu closes automatically and your training session resumes.

### Training Modes
* **Koch (`'k'`):** Learn characters progressively using the Koch method, which adds a few new letters at a time. You can configure your **Start level**, maximum **Level**, and the **Char count** (number of characters per exercise).
* **Word (`'w'`):** Practice Morse code using real words of **3, 5, or 7 characters**, curated to cover every letter of the alphabet.

### General Options (Both Modes)
* **Whole word:** When enabled, you hear the Morse code for all letters in the exercise at once before keying them back character by character.
* **Morse WPM:** Sets the speed (Words Per Minute) at which characters are played and must be keyed.
* **Defaults:** Resets all settings back to factory defaults.

### Scheme, PCB and housing
* The gerbers are in map 'pcb', also the bill of materials.
* The scheme is in 'images', also a photo of the dial switch.
* A casing, consisting of two parts, is in map 'casing'.
* You might combine the trainer with my 3D printed morse straight key: https://www.crealitycloud.com/nl/user/@user8007130711/model

| ![Controllers](images/controls.jpg) | ![Used display](images/display.jpeg) | ![Trainer](images/trainer.jpeg) | ![Training](images/set.jpeg) |

### Translating
* Change the three lists of 100 words (3, 5 or 7 characters) in WordPicker.cpp to the language you want. Also, the 'what-to-do' in main.cpp and translate the two settings menu in SettingsUI.cpp.
* When making these lists of words, take care all characters are in.
