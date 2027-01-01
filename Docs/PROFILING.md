# Profiling and frame budget

Target: 60 FPS, 16.67 ms.

## In Play

1. Press **F3**. The overlay shows FPS, frame time, and whether the frame is over 16.67 ms.
2. Open the console with **`** and run:
   - `stat unit`
   - `stat gpu`
   - `stat scenerendering`
3. Press F3 again to hide the overlay.

## Unreal Insights

1. **Tools → Profile → Unreal Insights** or run `UnrealInsights.exe`.
2. Start a trace, Play for 30 seconds on Ashwake, stop the trace.
3. Look at Game, Render, and GPU tracks. Spikes over 16.67 ms need a note in the PR.

## GPU

1. `ProfileGPU` in the console, or **Ctrl+Shift+,**.
2. Check Lumen, Virtual Shadow Maps, and Niagara first.
3. World Partition maps should not load the whole planet at once.
