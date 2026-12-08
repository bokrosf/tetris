# Development Summary

## Configuration
Using a file instead of hard coded values opens up new possibilities:

- game customization
- faster development iteration
- readability

Modular approach with a global variable was a good decision. The configuration is easily accessible by any software component. The module has the following responsibilities:
- loading
- validation
- makes values accessible to other components

Currently uses JSON format but a YAML format would increase readability and be more convinient to edit.

## Serialization
All persisted textual data is JSON serialized. In the future it would be beneficial to try YAML format, because of increased readability and editing convinience.

## Input Handling
The first approach provided a way to querry the keyboard keys' pressed state in the current frame.

The following needs arised:
- gamepad support
- rebindable control actions
- human readable control settings

Controls bindings became stored as a serialized map. Action names and their corresponding keyboard key and gamepad button names. Action names used throughout the program. The new input module interface accepts an action name instead keycodes.

Action name -> keycode mapping worked as before, but not with gamepad buttons. Keyboard key events were repeated by the OS, but gamepad button events not. So if the user pressed down the gamepad button, the first frame contained the down event, but there were no down event in the next frame.

The game's update code checks in every frame whether the action is in a down state. So the input module started to keep track of the actions's states.

The next problem arised at scene changing. When the OK action was active and the scene change happened in the next frame, the action was still active in the next frame because the release event haven't occured yet or the button was pressed down continuously. So the previous scene's input action had an effect on a seperate scene's action. I came up with the following solution:

1. When the current scene changes than all action enters finished state. This simulates as if keys/gamepad buttons were released.
2. Input state update skipped in the next frame, so the previously paused scene's update function able to reset it's input guard states by detecting a key/button release.
3. Input state update continues after the skipped frame.

**Future plans:**
- OOP approach for input usage because almost every input action had seperate bool flag or a cooldown time_point state.
- Input could be enabled, disabled, state checked, cooldown.
- An InputAction should be defined that represents an action, can hold guard state and calls into the input module checking whether event's occured.

## Scene Loader
Scene loading queues requests instead of commands. Control flow is easier to follow and there's no need to store references to scenes in a closure.

The future plan is to implement scene serialization so there will be no need for inheritence like in previous projects. Scenes become data and they can be referenced by their names instead of enums, sub classes.

## Time Context
Time context switching simplified by storing the sum of their inactivity and now() returns the SDL time minus the summary. No need for supportive objects that are referenced and updated in each time context switch.

## UI
Serializing the UI elements was a big step ahead. UI can be defined by markup and can be edited without recompilation. When the running code reloads the UI it can be used like hot reloading.

Updating the UI state mostly happens after the logic's update in every frame, by projecting the logic state. Then the UI is rendered by it's current state. The idea is a bit similar to Flutter's.

## Audio
Audio playback was a new experience.
- It's recommended to create seperate channels to play sounds simultaneously.
- The channel's buffer should be cleared to stop playing the previous sound, before writing new data into it. This provides a responsive experience to the user instead of the looping sound.
