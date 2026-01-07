@echo off
echo Initializing git repository...
git init

echo Adding remote repository...
git remote add origin https://github.com/ZhangBoyanEvens/MAPP_Fall-Detection-Safety-Vest.git

echo Adding files...
git add .

echo Committing changes...
git commit -m "Initial commit: Fall Detection Safety Vest system with ESP32 and STM32 modules"

echo Pushing to GitHub...
git branch -M main
git push -u origin main

echo Done!
pause

