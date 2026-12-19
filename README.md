# My ERP Pro — Progiciel de Gestion Intégré (Windows Natif)

**My ERP Pro** est un progiciel de gestion intégré (PGI / ERP) de bureau natif pour Windows x64, développé en **C++20 / Win32 API / Direct2D / DirectWrite / SQLite / JSON**.

> **Important :** La compilation Win32/MSVC et la génération de l'installateur `MyERPPro-Setup-x64.msi` s'exécutent obligatoirement sur un runner Windows via GitHub Actions (`windows-latest`), et jamais sous Linux ni directement dans Google Colab.

## Architecture modulaire

Le projet produit un exécutable `MyERPPro.exe` accompagné de 10 DLL métier spécialisées :

- `MyERPPro.Core.dll` — Modèles partagés, configuration JSON, formatage français, logs, chemins `%LOCALAPPDATA%\MyERPPro\`.
- `MyERPPro.Security.dll` — Hachage PBKDF2-HMAC-SHA256 natif Windows CNG (`bcrypt.h`), gestion des rôles RBAC et sessions.
- `MyERPPro.Data.dll` — Couche SQLite (RAII, transactions, WAL, schéma 25+ tables, sauvegarde/restauration en ligne, journal d'audit).
- `MyERPPro.Inventory.dll` — Articles, catégories, mouvements de stock, alertes de rupture, valorisation.
- `MyERPPro.Sales.dll` — Clients (CRM), interactions, devis, commandes, facturation, avoirs, règlements, calculs HT/TVA/TTC.
- `MyERPPro.Accounting.dll` — Plan comptable PCG indicatif, écritures automatiques équilibrées, balance, bilan de gestion et compte de résultat indicatif.
- `MyERPPro.HR.dll` — Salariés, contrats, demandes de congés/absences (accès protégé par RBAC).
- `MyERPPro.Business.dll` — Fournisseurs, commandes d'achat (réception → entrée stock), projets/tâches, GED sécurisée, recherche globale multi-modules, KPIs tableau de bord.
- `MyERPPro.Reporting.dll` — Génération PDF native C++ (factures et rapports), exports CSV (UTF-8 BOM Excel FR) et JSON.
- `MyERPPro.UI.dll` — Interface Windows 11 Fluent Design (Direct2D + DirectWrite), mode clair/sombre, accentuation personnalisable, graphiques temps réel.

## Démarrage rapide (GitHub Actions → MSI)

1. Transférez le contenu de ce projet dans un dépôt GitHub.
2. GitHub Actions détecte automatiquement `.github/workflows/build-msi.yml`.
3. À chaque `push` sur `main` (ou déclenchement manuel via l'onglet **Actions**), le workflow :
   - Configure MSVC x64 et CMake sur `windows-latest`.
   - Télécharge SQLite3 et `nlohmann/json` via `FetchContent`.
   - Compile l'intégralité de la solution en **Release x64**.
   - Exécute la suite de tests automatisés `MyERPPro_Tests.exe` (CTest).
   - Installe WiX Toolset v4 et génère `MyERPPro-Setup-x64.msi`.
   - Vérifie la présence de tous les binaires et publie les artefacts téléchargeables.
4. Téléchargez `MyERPPro-Setup-x64-MSI` depuis l'onglet **Actions** et installez le logiciel dans `C:\Program Files\My ERP Pro\`.

## Compte administrateur par défaut

- **Identifiant :** `admin`
- **Mot de passe :** `Admin@2026!`

*(Changez ce mot de passe dès la première connexion dans le module **Utilisateurs & Droits**.)*

## Mentions de conformité

- **Comptabilité :** outil de gestion financière indicative, non certifié pour des obligations fiscales réglementaires sans validation spécialisée.
- **Facturation électronique :** architecture évolutive prête (champ `einvoice_status`), logiciel non certifié PDP/PPF à ce stade.
- **Ressources humaines :** gestion administrative interne uniquement (aucune paie réglementaire DSN automatisée).
