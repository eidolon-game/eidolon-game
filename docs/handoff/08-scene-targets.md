# 08 · Lotto F · Interlocutori e obiettivi dei capitoli 4–26

17 dicembre 2026. Proprietario 08. Ramo locale `feature/08-scene-targets` da Game E `c8daee6842826846724c1dd79b264753ad722a48`. Codice e prove `0916de959e6062840e42866908ec54ac7172fac0`. Nessun innesto comune aggiuntivo. Il modulo richiede quelli già separati nella patch 02 dei lotti precedenti.

## Caso riprodotto

Su E, registrando l'azione dopo il callback del personaggio nella prova standalone, le due battute del capitolo 17 e le due del 26 vengono salvate tutte a `route_5`. Il generatore crea soltanto i punti numerati. Un punto generico all'uscita basta per confermare le battute, senza identificare Riven, Selene o Aurelion.

Su F, ogni interazione di capitolo richiede un bersaglio con il proprio ruolo. La numerazione visibile parte da 1 e il tag di stazione parte da 0.

| Mappa e azione | Punto visibile | Tag necessari sullo stesso ATargetPoint |
| --- | --- | --- |
| Capitolo 4, udienza con Aldren | 4 | `route_3`, `route_target_aldren` |
| Capitolo 17, Riven | 2 | `route_1`, `route_target_riven` |
| Capitolo 17, Iris | 3 | `route_2`, `route_target_iris` |
| Capitolo 17, Selene | 4 | `route_3`, `route_target_selene` |
| Capitolo 22, ritrovamento di Noah | 5 | `route_4`, `route_target_noah` |
| Capitolo 26, offerta e risposta | 4 | `route_3`, `route_target_aurelion` |
| Capitolo 26, incontro di combattimento | 1 | `route_0`, `route_target_final_battle` |
| Capitolo 26, scelta dopo la vittoria | 6 | `route_5`, `route_target_origin` |

## Contratto e dipendenze

In `Source/Eidolon/Quest/Route/` la tabella `EidolonRouteAnchors.inl` contiene 100 associazioni tra capitolo, ID dell'azione, stazione e ruolo. Lo zero nella prima colonna indica un'associazione ricorrente. La regola di disponibilità decide quando l'azione è utilizzabile. Più battute o azioni possono fare capo allo stesso ruolo e lo stesso punto può esporre più ruoli. Ogni ruolo deve apparire su un solo bersaglio per mappa. Le prove dinamiche dei 100 piani della Scala mantengono i propri punti. Il dialogo opzionale del capitolo 6 conserva le due interazioni di Edran.

`EidolonRouteAnchors.h` e `EidolonCampaignRoute.h` leggono gli ID stabili. Il generatore `scripts/create_route_chapters.py` legge la stessa tabella, controlla i conflitti e verifica i tag alla creazione. `EidolonCampaignRouteGameMode.h/.cpp` usa il risolutore esistente `EidolonAbyss::FindTaggedActor` all'apertura della scena. Verifica l'attore registrato e i tag al momento dell'input, della battuta e del salvataggio. La normale interazione richiede anche autorità, visibilità e distanza entro 180 cm. La vittoria richiede il nemico registrato sconfitto. La perdita del bersaglio non assegna credito. `EidolonCampaignRouteText.h` indica l'interlocutore attraverso il prompt esistente. Non si deducono ID dai testi tradotti.

**Rigenerare le mappe di prova in una copia pulita.** Le vecchie mappe con i soli numeri non hanno il ruolo richiesto. Il generatore rifiuta la sovrascrittura di mappe già presenti. In una scena personalizzata usare i tag sul TargetPoint che rappresenta l'interlocutore o l'oggetto. Un cartello non basta. Nessuna nuova classe di attore, mesh, animazione, voce, mappa aggiuntiva o modifica allo schema 1. Questi bersagli sono segnaposto sostituibili, senza simulazione di NPC.

## Riproduzione

Comandi da Game F in Bash. La variabile GAME_E punta a una copia separata di Game E. Se il commit è disponibile in locale si può creare tale copia con `git worktree add --detach ../game-E c8daee6`.

```bash
set -eu
GAME_E=../game-E
python3 scripts/validate_source.py
python3 -B scripts/create_authored_campaign_maps.py --validate
python3 -B tests/route_packages.py -v
python3 -B tests/continuity/run.py
python3 -B tests/continuity/run.py --sanitize
python3 -B tests/continuity/save_parity.py "$GAME_E"
```

Per la suite C++ completa usare i due cicli in `docs/handoff/08-continuity.md`. Eseguiti con GCC 14.2 e Python 3.12.14, 24 eseguibili C++17 e sei controlli Python superati. ASan e UBSan superati sulle tre suite route e sulla prova di continuità. Il controllo del generatore usa un editor simulato su 23 capitoli e 100 piani della Scala.

La fixture usa il risolutore reale del gioco su attori sostitutivi e passa dal personaggio al GameMode. Nei quattro percorsi sono state esercitate rispettivamente 207, 207, 207 e 212 azioni con bersaglio di capitolo, comprese le ripetizioni. Prove con ruolo mancante, ruolo sull'attore sbagliato, ruolo duplicato all'avvio, attore assente, distrutto o senza autorità, stazione mancante, bersaglio cambiato dopo la registrazione e punto della battaglia perso alla sconfitta di Aurelion. I rifiuti sono verificati prima dell'avanzamento. Tre alterazioni intenzionali dei controlli su copie temporanee hanno causato il fallimento delle asserzioni previste.

`save_parity.py` compila separatamente E e F, registra i 29 campi di ogni scrittura riuscita dello slot simulato e confronta le sequenze. Identiche tutte le 1.981 istantanee, SHA-256 della rappresentazione di test `cecf27c6749b5bb9ccdead2ff5ac8d84d62c8b5f140c30cb50647ef3df9910e5`. La prova non produce file binari Unreal e non sostituisce il caricamento di un vero salvataggio E.

## Verifica nativa per 00 e 19

UE 5.6 e PowerShell non presenti. Controllo obbligatorio UE e generazione reale terminati con stato 1. Comando Win64 terminato con stato 127. Nessuna compilazione UE, serializzazione nativa, build, cook, avvio o partita osservata.

Seguire `docs/handoff/08-campaign-route.md` in una copia di prova, con generazione aggiornata e avvio da `Saved/DistributionCampaignPrototype/Windows/Launch-Campaign-Prototype.bat`. Dopo le tre fazioni e la richiesta di aiuto del 17, E o X al punto 6 deve lasciare intatta la battuta. Raggiungere prima Riven al 2, ricaricare, poi Selene al 4. Provare la rimozione del solo tag di Selene in una copia di mappa. Verificare il messaggio di bersaglio assente e il checkpoint invariato. Ripristinare il tag e ricaricare la scena. Nel 26 provare le due battute al punto 4, il combattimento all'1 e la scelta con 1–4 o croce direzionale al 6. Ripetere con copie di salvataggi E e controllare entrambi gli idiomi. Il bundle Prima Discesa di 00 rimane da confrontare.
