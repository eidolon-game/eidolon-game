# 08 · Rientro quando la mappa successiva manca

18 dicembre 2026. `feature/08-campaign-recovery` da Game `5791c74a078f55f85f637bd80dea2802aa3802ce`, correzione e prove `d43ffb7cc88dcdde3766e06d661cd8a63d921808`. 08 mantiene il solo adattatore di scena, integrazione a 00 e collaudo Win64 a 19 e 20.

Su questa base, con CampaignChapter05 assente, E all'uscita del 4 aggiornava lo stato vivo e lo slot al capitolo successivo prima di verificare la destinazione. Il test iniziale si ferma sul confronto dei campi. Un riavvio a freddo avrebbe richiesto il pacchetto mancante.

Ora `Source/Eidolon/Quest/Route/EidolonCampaignRouteGameMode.cpp` calcola il nome della destinazione con `MapName` prima di confermare una partenza, l'apertura della Scala o il completamento di una prova. Il messaggio IT/EN invita a riprovare al punto corrente. Il controllo di viaggio rimane anche al momento dell'apertura. Stato, schema, comandi, dati narrativi e contratti comuni sono invariati.

## Prova standalone

```bash
python3 scripts/validate_source.py
python3 -B tests/continuity/map_recovery.py
python3 -B tests/continuity/map_recovery.py --sanitize
python3 -B tests/continuity/optional_reentry.py
python3 -B tests/route_packages.py -v
```

`tests/continuity/map_recovery.h` usa il personaggio, il GameMode, il port e i metodi del sottosistema compilati dai sorgenti. `map_recovery.py` riusa la fixture del Custode e prepara solo i checkpoint necessari. In `transport.h` si può rendere indisponibile un singolo pacchetto lasciando installata la stanza corrente. Attori, viaggio, esistenza pacchetti e slot in memoria sono simulati.

Superate sei transizioni con GCC C++17 anche con ASan e UBSan. Capitoli 4 → 5, 22 → 23, apertura della Scala, piani 1 → 2, piano 100 → capitolo 23 e 23 → 24. Due tentativi a pacchetto assente producono zero scritture, 29 campi immutati e rientro nella stanza originale. Ripristinato il pacchetto, il primo salvataggio viene negato e il successivo riesce. Nel medesimo incontro al 100, un solo spawn e 25 XP anche dopo la ripetizione del segnale di sconfitta. Passati validatore, sei prove di packaging e regressioni opzionali. Nessun finale rieseguito.

## Prossimo passo

Su host UE 5.6 autorizzato usare una build di prova con un pacchetto di destinazione omesso, conservando il salvataggio di prova isolato. Con E / X verificare il messaggio, con R / Y e riavvio dal launcher `-EidolonAuthoredCampaign` verificare lo stesso obiettivo. Ripristinare la build completa e riprovare. Resta da controllare il caricamento effettivo, incluso un pacchetto esistente ma illeggibile o rimosso dopo il controllo. L'intervento non ripara file già compromessi. Nessun Editor, livello binario, build o partita osservata su questo host.

## Secondo intervento · Uscita dopo la conferma

Base `4b839920f1537d6a4c130487bc99d84e1145a94b`, codice e prova `32ae18945164d5abb6cd47a49cb9dcaf2774f47a`. La prova ha riprodotto il viaggio dal capitolo 23 alla Scala dopo la rimozione del tag `route_5`. A checkpoint già confermato il vecchio codice controllava solo la prossimità. Il GameMode ora richiede anche la validità della stazione. Nella stanza del capitolo serve il ruolo `route_target_exit`, mentre i piani della Scala hanno solo il tag numerato. Se il punto 6 non è più utilizzabile, il suggerimento in italiano e inglese indica R / Y per raggiungere la destinazione già guadagnata. Nessun secondo accredito.

Ripetere i due comandi `map_recovery.py` sopra. I sei casi passano anche con ASan e UBSan. La prova estesa rimuove il numero, il ruolo quando previsto e simula la distruzione dell'attore. Verificati sia il riuso dell'uscita ripristinata sia R / Y con il punto ancora assente dopo il boss del piano 100.

Riusciti il validatore dei sorgenti, i sei controlli di packaging e `python3 -B scripts/create_authored_campaign_maps.py --validate`. La prova `python3 -B tests/continuity/guidance.py --report /tmp/eidolon-guidance.tsv` produce i medesimi 140 record del ramo di partenza. Per controllare le transizioni modificate è stato selezionato un solo scenario esistente in `tests/continuity/journey.h` con `Journey J; J.Prologue(); J.Abyss(); J.Route(3);` nella sola unità di prova temporanea. Risultato standalone fino a Libertà con 26 capitoli, 100 piani dell'Abisso, 100 della Scala, 44 battute obbligatorie e 499 scritture ritentate e rilette. Gli altri finali non sono stati rieseguiti. Il percorso usa gli innesti locali già proposti a 00, invariati, senza il produttore di Integrazione.

Prossimo controllo in UE 5.6 con 00 e 20. Su una copia di prova, rimuovere il ruolo dell'uscita al capitolo 23 dopo la conferma del passaggio e rendere indisponibile il punto 6 al piano 100 dopo il boss. Verificare che E / X non apra il livello, che il messaggio sia visibile e che R / Y riparta nella mappa successiva con il medesimo inventario e i medesimi XP. Nessuna modifica alle mappe binarie in questo lotto.
