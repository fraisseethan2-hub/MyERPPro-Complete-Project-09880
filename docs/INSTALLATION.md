# Guide d'installation — My ERP Pro

## Prérequis
- Windows 10 (1903+) ou Windows 11 en **64 bits (x64)**.
- Droits administrateur pour l'installation dans `C:\Program Files\My ERP Pro\`.

## Installation via MSI
1. Téléchargez `MyERPPro-Setup-x64.msi` depuis les artefacts GitHub Actions.
2. Double-cliquez sur le fichier `.msi`.
3. Suivez l'assistant d'installation WiX (choix du répertoire possible, par défaut `C:\Program Files\My ERP Pro\`).
4. À la fin, lancez **My ERP Pro** depuis le Bureau ou le menu Démarrer.

## Réparation et désinstallation
Depuis **Paramètres Windows → Applications → Applications installées → My ERP Pro**, vous pouvez réparer ou désinstaller le logiciel. Les données situées dans `%LOCALAPPDATA%\MyERPPro\` ne sont pas supprimées.
