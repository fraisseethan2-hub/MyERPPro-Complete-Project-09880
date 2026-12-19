# Architecture technique — My ERP Pro

## Vue d'ensemble

My ERP Pro suit une séparation stricte entre :
1. **Présentation (`MyERPPro.UI`, `MyERPPro.App`)** : Win32 API native, rendu vectoriel Direct2D et typographie DirectWrite, manifest Per-Monitor DPI v2.
2. **Services métier (`Inventory`, `Sales`, `Accounting`, `HR`, `Business`, `Reporting`)** : chaque module est compilé en DLL indépendante avec macros d'export explicites (`MYERP_<MOD>_API`).
3. **Socle & Sécurité (`Core`, `Security`, `Data`)** : persistance SQLite thread-safe en mode WAL, hachage PBKDF2-HMAC-SHA256 via Windows CNG (`bcrypt.h`).

## Stockage des données utilisateur

Aucune donnée utilisateur n'est stockée dans `C:\Program Files\My ERP Pro\` :
- Base de données : `%LOCALAPPDATA%\MyERPPro\myerppro.db`
- Documents GED : `%LOCALAPPDATA%\MyERPPro\Documents\`
- Sauvegardes SQLite : `%LOCALAPPDATA%\MyERPPro\Backups\`
- Exports PDF/CSV/JSON : `%LOCALAPPDATA%\MyERPPro\Exports\`
- Journaux applicatifs : `%LOCALAPPDATA%\MyERPPro\Logs\`

Cette séparation garantit la préservation intégrale des données lors d'une mise à jour ou d'une désinstallation standard via le MSI.
