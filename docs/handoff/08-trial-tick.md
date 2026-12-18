# Trial08 · Primo incontro con la Zecca d’ossario

18 dicembre 2026 · 08 → Integrazione e collaudo. Ramo locale `feature/08-trial`. Game da `0f0c9969bdf361ff18d2c1b867c1793f6a9d0bb1` a `be4f79bc87e72b15e9d24dbafee56b7dc1f9a534`. Docs da `777682f`, prenotazione `1619614`. Rami e PR di Game, Docs e Tools ricontrollati. Nessun conflitto sui due file interessati.

## Difetto e risultato

Al punto 2 di `/Game/Eidolon/QA/Trial08` il comando E / X funziona entro 180 cm da `trial_monster`. Con Kael in (6230, 0, 98) e il segnale in (6400, 0, 110), la Zecca appare in (6750, 0, 45). Il giocatore si trova a 520 cm in orizzontale dal nemico. Il vecchio suggerimento gli chiedeva di schivare, ma a quella distanza il nemico non inizia il balzo. La prova ha riprodotto il difetto. Il giocatore poteva già avanzare avvicinandosi da solo.

`Source/Eidolon/Quest/Trial/EidolonTrialGameMode.cpp` ora legge la distanza orizzontale dal nemico attivo e usa la stessa costante `EidolonOssuaryTick::AggroRange` del mostro. Nessuna modifica ad attacchi, collisioni, generatore, HUD, input, crediti o checkpoint.

| Distanza in piano | Indicazione IT | Indicazione EN |
| --- | --- | --- |
| 520 cm e 420 cm | Avvicinati alla Zecca per provocare il balzo. | Move closer to the Tick to bait its leap. |
| 400 cm inclusi, con vista libera nel test | Zecca d'ossario. Schiva il balzo e contrattacca. | Ossuary Tick. Dodge the leap and counterattack. |

La distanza orienta il giocatore. La classe della Zecca conserva le decisioni su visibilità, dislivello, preparazione e recupero.

## Prove e applicazione

`tests/trial/probe.h` usa le coordinate del generatore, l’interazione del pawn e il comportamento C++ del mostro. Fuori portata il nemico rimane fermo per 22 passi simulati di 50 ms. Poi il personaggio si avvicina. Alla soglia il nemico avvia il balzo. L’incontro resta attivo, senza avanzamenti o accrediti anticipati. Il test continua fino al drago, alla ripartenza e alla vittoria.

Scegliere una riga per la copia QA di Game. Su `863c0e1` occorrono prima i prerequisiti 08 e la proposta condivisa 00 della consegna iniziale. L’adozione del parametro che disabilita i crediti di campagna in `Configure` resta a Integrazione.

| Base locale | File | SHA-256 |
| --- | --- | --- |
| `0f0c996`, Trial08 con lettura dello stato di Kael | `Eidolon-08-Trial-Zecca.patch` | `4441bc6246560aa41a952032d03f01db117c6981a2104ce601a781ddb505523f` |
| `f8cee09`, prima di Trial08 | `Eidolon-08-Trial-Zecca-completa.patch`, nove file inclusi atterraggio e lettura per Blueprint | `6a922a61df1cd9b9a55c597fcfee98278fb3c554966c961ce460b0ceb453ccd8` |

```bash
git apply --check "$PATCH"
git apply "$PATCH"
python3 -B scripts/validate_source.py
python3 -B scripts/create_trial_08.py --validate
python3 -B tests/trial/verify.py
python3 -B tests/trial/verify.py --sanitize
```

Validazione sorgenti e layout superata. C++ standalone riuscito anche con ASan e UBSan. Riapplicazione su tre copie temporanee da `0f0c996`, `f8cee09` e `863c0e1` con i prerequisiti indicati e identico log della prova standard.

**Passo UE.** Con 00 avviare Trial08 in una copia QA, completare il tratto sul muro e premere E / X entrando nel raggio del punto 2 dal lato di arrivo. Avvicinarsi, controllare il cambio di indicazione e verificare il contatto del balzo a terra, la schivata e la ripresa al 2 con R / Y. Ripetere con stick e in entrambe le lingue. La fixture sostituisce fisica, controller ed editor. Restano da verificare la mappa, il rig e la resa in Unreal, i primi 15 secondi e la durata reale della sequenza. Nessuna build Windows, modifica a scene di 19, pubblicazione o spesa.
