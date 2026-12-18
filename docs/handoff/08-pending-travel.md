# 08 · Protezione del checkpoint durante il cambio di scena

18 dicembre 2026. Ramo locale `feature/08-campaign-recovery`, Game da `b4093d1d823d393dce3aba61736f07d47162a063` a `84149e0534f58d675cba266a5dc32af29d13ff26` per codice e prova. Docs da `afecdb3`, prenotazione `60a07a8`. Tools `fbe3975` invariato. Nessuna PR.

Al capitolo 26, dopo R / Y nella stessa mappa, il nome del livello rimane corretto anche per la scena in uscita. Nel test, prima della correzione, il vecchio GameMode poteva avviare lo scontro, registrare una memoria, accreditare la sconfitta di Aurelion e confermare Origine quando il viaggio era già stato richiesto. Sono eventi provati in momenti distinti del capitolo. Il caso più grave rendeva definitiva una scelta dopo la richiesta di ripartenza.

In `Source/Eidolon/Quest/Route/EidolonCampaignRouteGameMode.h` e `.cpp` la vecchia scena smette di ricevere azioni e sconfitte immediatamente prima di chiamare `OpenLevel`. Il blocco appartiene alla sola istanza in uscita. Il dialogo interattivo viene nascosto, l'epilogo già acquisito resta leggibile. R / Y può riprovare il viaggio. Se il controllo del pacchetto rifiuta la prima partenza, il blocco non scatta. Nessuna modifica al salvataggio, alle classi condivise o al produttore.

## Prova riproducibile

Dalla radice della copia combinata Game, con C++17 e Python 3.

```bash
set -e
python3 -B tests/continuity/map_recovery.py
python3 -B tests/continuity/map_recovery.py --sanitize
python3 -B tests/continuity/optional_reentry.py
python3 -B tests/continuity/guidance.py --report /tmp/eidolon-guidance-travel.tsv
python3 -B tests/route_packages.py -v
python3 -B scripts/validate_source.py
```

`tests/continuity/map_recovery.h` ricava i checkpoint dalle transazioni del consumer. La prova passa per i metodi del personaggio, il GameMode, il delegato registrato e lo slot in memoria. Sulla base con la sola prova nuova la riga era `Pending reload blocked spawn=0 memory=0 defeat=0 ending=0`. Ora restituisce quattro 1, con zero tentativi di scrittura tardivi e 29 campi invariati. Ripetendo il viaggio e scegliendo due volte nella nuova stanza si ottiene una sola scrittura per Origine. Superate le sei transizioni anche con ASan e UBSan, i quattro casi opzionali, i sei controlli di packaging e la validazione dei sorgenti. I 140 record IT/EN corrispondono alla base. Ripetuto il solo percorso esteso fino a Libertà con lo script `prove/one_route.py` della consegna precedente, 26 capitoli, 100 piani per dungeon e 499 scritture ritentate e rilette.

## Collaudo da completare con 00 e 20

Su host UE 5.6 autorizzato, avviare il launcher della campagna con uno slot di prova isolato. Con Aurelion a un colpo dalla sconfitta, richiedere R / Y prima del colpo finale nello stesso fotogramma. Verificare l'ordine con un breakpoint su `Travel` e `OnDefeated`. Rientrando, lo scontro deve essere ancora da vincere, senza XP in più. Dopo la vittoria, al punto 6 provare R / Y seguito da 2 o destra prima del cambio di mondo. Al rientro la scelta deve restare aperta. Confermare solo allora e riavviare per controllare l'epilogo.

Il test standalone simula l'intervallo fra richiesta e apertura del livello, attori, danni e disco. Non stabilisce se la sequenza avvenga allo stesso modo nell'input nativo. Nessuna build, apertura reale, lettura da disco o partita osservata. L'integrazione con il produttore `d22cbb0` e con i sei innesti storici resta a 00.
