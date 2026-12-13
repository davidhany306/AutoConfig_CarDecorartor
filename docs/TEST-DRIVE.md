# Test Drive Edition presentation guide

## End-to-end demonstration

1. In **Select Vehicle**, choose a car and build it. The Factory Method returns a Corvette, Mustang, or BMW M4 through the shared Car interface.
2. In **Customize**, select a paint and add Performance Package, Sports Wheels, Carbon Fiber, GPS Navigation, or Premium Audio. Decorator adds each option around the existing car. Its price flows through the same checkout used by AutoConfig-Code.
3. In **Checkout**, choose a payment method and confirm the quote. Strategy selects the cash, installment, or financing calculation without changing the configured car.
4. Select **Start Test Drive**, then **Start**. The previous driving simulation still calculates the speed, fuel, health, score, and distance. When its score or health changes, Game notifies ScoreObserver and HealthObserver through the Observer interface.
5. Open **Developer Mode** to see live C++ trace events. Open **Code** and **UML Diagrams** for Observer, then switch to Singleton in the same viewer. GameManager is the only singleton added by the game and stores the high score until the app closes. Checkout passes the confirmed build through ConfiguratorController. Restart clears the current run and preserves the high score. Revising the build or quote requires confirmation again.

The game uses illustrative handling, fuel, and damage settings. The Performance Package raises acceleration, Sports Wheels increase steering response, and Carbon Fiber lowers simulated weight and fuel use. GPS provides traffic and roadwork cues. Premium Audio enables an optional original soundtrack on Windows. Other accessories are listed in the vehicle setup and retain their original configurator behavior.

## Added files

| Path | Role |
| --- | --- |
| `src/game/DriveSimulation.hpp`, `src/game/DriveSimulation.cpp` | Simulation tuning, traffic, obstacles, collisions, fuel, distance, and score. |
| `src/game/GameController.hpp`, `src/game/GameController.cpp` | Qt timer, keyboard input, game lifecycle, observer readings, audio, and developer trace. |
| `src/game/Game.hpp`, `src/game/Game.cpp`, `src/game/Observer.hpp` | C++ subject, Observer interface, ScoreObserver, and HealthObserver. |
| `src/game/GameManager.hpp`, `src/game/GameManager.cpp` | High-score singleton. |
| `ui/TestDrivePage.qml`, `ui/GameRoad.qml`, `ui/TelemetryDashboard.qml` | Responsive game layout, vector car artwork, road renderer, controls, and HUD. |
| `docs/observer.svg`, `docs/singleton.svg` | UML class diagrams shown in the existing viewer. |
| `assets/game/drive-loop.wav` | Original loop used by Premium Audio on Windows. |
| `tests/DriveTests.cpp` | Observer, Singleton, vehicle profile, and simulation tests. |
| `docs/TEST-DRIVE.md` | Presentation and file guide. |

## Modified files

| Path | Change |
| --- | --- |
| `src/controllers/ConfiguratorController.hpp`, `src/controllers/ConfiguratorController.cpp` | Confirm checkout, invalidate it when choices change, and expose the new source tabs. |
| `src/main.cpp` | Inject the game controller and extend the end-to-end QML smoke test. |
| `ui/Main.qml` | Add Test Drive as a fourth stage and launch it from the confirmation dialog. |
| `ui/PatternCodeViewer.qml`, `ui/PatternDiagramViewer.qml` | Show Observer by default in Test Drive and allow switching to Singleton. |
| `assets/pattern-source.qrc`, `CMakeLists.txt` | Embed new source files, diagrams, and soundtrack and compile the game and tests. |
| `README.md` | Launch, control, build, and verification instructions. |
