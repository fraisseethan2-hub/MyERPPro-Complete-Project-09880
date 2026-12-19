# Guide d'utilisation — My ERP Pro

1. **Connexion** : saisissez `admin` / `Admin@2026!` au premier lancement.
2. **Tableau de bord** : les KPIs (CA HT, trésorerie 512, valeur stock, factures en attente) et les graphiques Direct2D sont calculés directement à partir de SQLite.
3. **Chaîne commerciale complète** :
   - Créez un **client** dans *Clients (CRM)*.
   - Créez un **devis** dans *Ventes & Devis*, puis cliquez sur **Devis -> Commande**.
   - Dans *Facturation*, créez ou convertissez en **facture**, cliquez sur **Valider / Régler** pour décrémenter automatiquement le stock et générer les écritures comptables équilibrées (`VE`, `BQ`), puis cliquez sur **Générer PDF**.
4. **Achats & Stocks** : créez une commande fournisseur, puis cliquez sur **Réceptionner -> Stock** pour alimenter automatiquement les quantités disponibles.
5. **Mode clair / sombre** : utilisez le bouton en haut à droite. La préférence est sauvegardée dans `Configuration.json`.
6. **Sauvegarde & Restauration** : dans *Paramètres*, sauvegardez ou restaurez la base SQLite en un clic.
