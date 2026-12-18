\# Gemini Live Overlay (C++)



Une bulle flottante légère écrite en C++ natif (Win32 + GDI+) qui affiche une animation de points en bas de l'écran et lance \*\*Gemini Live\*\*.



\## Fonctionnalités

\- \*\*Raccourci clavier global\*\* : Appuyez sur `Ctrl + Espace` n'importe où pour déclencher l'assistant.

\- \*\*Activation vocale\*\* : Dites \*"Ok Google"\* ou \*"Hey Gemini"\* (via Windows Speech Recognition).

\- \*\*Ultra-léger\*\* : Aucune dépendance externe (utilise uniquement les API natives de Windows).



\## Compilation

1\. Installez \*\*Visual Studio\*\* avec le module \*Développement Desktop en C++\* et le \*SDK Windows 10/11\*.

2\. Ouvrez un terminal dans le dossier du projet :

&#x20;  ```bash

&#x20;  mkdir build \&\& cd build

&#x20;  cmake ..

&#x20;  cmake --build . --config Release

&#x20;  ```



