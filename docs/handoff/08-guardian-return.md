# 08 · Rientro dal Custode al capitolo 4

18 dicembre 2026. Ramo `feature/08-campaign-recovery`, Game `beefd3e753df1f7202f806232a411b07c096b198` → `2c25f1c54f6f5633deae201bb04767d84c9c3b2a` per codice e prova. Docs da `234d418`, prenotazione `0b74c39` aggiornata fino a `98cdfac`. Tools `fbe3975` invariato. Nessuna PR.

## Difetto e correzione

Il test usa una copia del checkpoint dopo il Custode. Aggiungendo solo `route_dialogue_4_0` senza `route_guild_door`, il caricamento e `AcceptsDescent` riescono, mentre `CanResume` fallisce. È una fixture incompatibile costruita per il test. Non è stato osservato un produttore che generi lo stato durante una partita normale.

Prima l'interazione all'uscita richiedeva comunque `/Game/Eidolon/Maps/CampaignChapter04`. Al caricamento, la scena successiva avrebbe rifiutato di associare gli obiettivi. Ora `Source/Eidolon/Quest/Route/EidolonRouteAbyssGameMode.cpp` verifica l'identica destinazione tramite `AEidolonCampaignRouteGameMode::ResumeMap` prima di partire. Se il checkpoint è incompatibile, l'avviso distingue il problema dall'assenza del pacchetto. Se il segnale di uscita manca o è ambiguo, E / X lo segnala in italiano o inglese. Nessuna riscrittura dello slot e nessuna riparazione automatica delle ricevute.

## Riproduzione standalone

Con C++17 e Python 3 dalla radice Game della copia combinata.

```bash
set -e
python3 -B tests/continuity/guardian_return.py
python3 -B tests/continuity/guardian_return.py --sanitize
python3 -B tests/continuity/map_recovery.py
python3 -B tests/continuity/optional_reentry.py
python3 -B tests/continuity/guidance.py --report /tmp/eidolon-guardian.tsv
python3 -B tests/route_packages.py -v
python3 -B scripts/validate_source.py
```

Le prove `tests/continuity/guardian_return*` usano il layout sorgente del piano 100, i metodi del personaggio, la classe base dei dungeon, i due GameMode 08 e il sottosistema. Vengono simulati attori, segnale di sconfitta, locale, disco e apertura del livello. La prova imposta il checkpoint prima del Custode a partire dalla fixture schema 1. La versione con ASan e UBSan e quella con solo i warning come errori, incluso `-Wshadow`, passano entrambe.

| Caso | Esito |
| --- | --- |
| Porta prima della vittoria, prima scrittura negata, conferma ripetuta | Un solo spawn, un solo salvataggio riuscito, 25 XP |
| Ricevuta fuori ordine, segnale assente, doppio o senza autorità, distanza, ostacolo o pacchetto assente | Nessun viaggio o tentativo di scrittura, tutti i 29 campi conservati |
| Ripristino del pacchetto e ingresso alla Gilda | La prima interazione salva `route_guild_door`. La ripresa propone `route_dialogue_4_0` con gli stessi XP |

Aggiornati i soli sostituti 08 dei servizi motore in `tests/continuity/{transport,scene,slot}.h`, due riferimenti all'istanza simulata nelle suite `journey.h` e `optional_reentry.h` e il controllo dell'ordine in `tests/route_packages.py`. Superati i controlli di viaggio e rientro, i quattro casi opzionali, la verifica dei 140 record IT/EN rispetto alla base, i sei controlli di packaging e il validatore. Lo scenario standalone Libertà, unico percorso esteso ripetuto dopo l'aggiornamento della fixture, conserva 499 scritture ritentate e rilette.

## Da verificare in UE con 00, 17 e 20

Sul launcher della campagna e con uno slot isolato verificare la sconfitta al 100, un errore di scrittura e la ripresa al segnale dello scontro. Provare l'uscita prima e dopo il ripristino di un pacchetto mancante. Sulla copia valida verificare l'apertura reale del livello, la porta della Gilda e il riavvio dal launcher alla prima battuta. Usare una fixture separata per il flag fuori ordine, verificando che il file resti intatto. Il test locale non verifica la fisica, il viaggio nativo, l'integrità dei pacchetti o la persistenza su disco. UE e il produttore `d22cbb0` assenti. Prologo, contratti, classi condivise, mappe binarie e script di build invariati.
