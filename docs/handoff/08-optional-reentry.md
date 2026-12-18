# 08 · Rientro da checkpoint con obiettivi facoltativi in sospeso

17 dicembre 2026. Ramo locale `feature/08-optional-reentry`. Base Game `91d6de0443d2784b14c1cecc28900133b0c5466c`, prove `c2db82bd25fdf780ad346c648cd0d389b2e7b518`. I due file nuovi sono `tests/continuity/optional_reentry.py` e `tests/continuity/optional_reentry.h`. Nessun blocco silenzioso o premio duplicato riprodotto nei casi esaminati. Codice di gioco, inventario persistente, schema e mappe rimangono invariati.

## Riproduzione da Game

Python 3.12.14, GCC 14.2 su Linux. La prima invocazione calcola il piano dai sorgenti. La seconda consente il confronto con il JSON consegnato in precedenza. L'opzione `--sanitize` richiede AddressSanitizer e UndefinedBehaviorSanitizer.

```bash
python3 scripts/validate_source.py
python3 -B tests/continuity/optional_reentry.py
python3 -B tests/continuity/optional_reentry.py --sanitize --plan ../Eidolon-08-authoring/dati/piano.json
```

La proiezione ha SHA-256 `5eba96ee1f78d7d69f37abbbbe8117c7ffccd93ae30744d0edf96c7e1bcc7569`. Il programma risolve anche le azioni **non ancora disponibili** da pacchetto, ruolo, stazione e coordinate di authoring. Verifica il ruolo sull'attore assegnato dal generatore. Un piano precedente con stazione errata o coordinate diverse causa uscita 1. La numerazione a schermo inizia da 1, quindi `route_2` corrisponde al punto 3.

## Casi da ripetere in una partita di prova

| Capitolo | Comandi e deviazione | Risultato standalone atteso e osservato |
| --- | --- | --- |
| 17 | Saltare Edran al 6. Dopo le tre fazioni, provare M al punto 8 prima del 7 e M ai punti 9 e 3 prima della frattura. Parlare con Edran al 7 e rimandare il diario. Scegliere Iris con E al 3. Ricaricare, riprovare Iris e poi Selene prima di Riven. | Gli input anticipati lasciano invariato il checkpoint. Un solo punto relazione per Iris. Al 2 Riven conferma la sua battuta, senza cambiare alleato. Il suggerimento passa a Selene. |
| 22 | M al 3 prima della richiesta, poi due volte al 9. Provare il passaggio al 4 prima della scomparsa. Ricaricare prima e dopo E al punto 2, ripetere la ricerca e tentare di raggiungere Noah al 5 in anticipo. | La seconda pressione al 9 non completa l'aiuto. Noah resta presente prima della conferma. Dopo si conserva il ricordo, la revisione aumenta di uno e il suggerimento indica il passaggio al 4. Il passaggio accetta E. |
| 25 | Con Iris scelta e richiesta in sospeso, al punto 3 usare M per il segnale ed E per Iris in entrambi gli ordini, con R e ripetizione del primo comando fra i due. Recuperare il diario all'8, ricaricare e riprovare. | `route_target_return_beacon` e `route_target_iris` sono sullo stesso TargetPoint. Ogni tasto registra soltanto la propria azione. I due ordini producono 29 campi identici, l'obiettivo diventa la battaglia e resta una copia del diario. |
| 26 | Dopo Aurelion, con segnale acceso e aiuto incompleto, premere 4 al punto 6. Tornare al 9, usare M e ricaricare. Ritentare aiuto e diario. | Il primo 4 non scrive, le altre tre scelte restano disponibili e il suggerimento mostra l'aiuto residuo. Al rientro si legge “4 Libertà”. Nessun finale selezionato. |

Nel codice del personaggio E corrisponde a X, M a R3, R a Y e 4 alla freccia sinistra del D-pad. Il controllo esegue i callback. La ricezione fisica di questi input richiede l'host.

## Prova e limiti

La prova precedente in `journey.h` copriva già le quattro conclusioni, la rinuncia agli obiettivi, il recupero tardivo e il rifiuto di eventi già registrati. Qui si parte dalla fixture di capitolo 4 di `EidolonCampaignRouteTests.cpp`. Solo per preparare i punti di prova si consumano azioni obbligatorie tramite `Available`, `Commit` e la transazione del vero port. Anche le ricevute degli scontri intermedi passano per quel contratto. I due ordini al 25 usano copie dello stesso checkpoint. Nessun ripristino arbitrario è stato aggiunto al gioco.

I casi mirati passano per `AEidolonCharacter`, `AEidolonCampaignRouteGameMode` e `UEidolonCampaignSubsystem`. Per Iris, la scomparsa di Noah e il diario si rifiuta prima una scrittura, si verifica il messaggio di errore, quindi si ricarica e si riprova. A ogni rifiuto si confrontano stato vivo e slot, tentativi, scritture, spawn e transizioni. R deve richiedere la mappa corrente e caricare una copia distinta dello stato. Si ricrea poi la scena con un nuovo sottosistema.

Il validatore dei sorgenti e la prova C++17 sono riusciti anche con i sanitizzatori. In una copia temporanea della sola unità di prova, cinque difetti introdotti separatamente hanno fatto scattare le rispettive asserzioni. I difetti erano relazione doppia, doppia revisione, M interpretato come E al 25, diario doppio e Libertà anticipata.

In questa esecuzione mancavano Unreal Editor, modulo Python `unreal` e file `.umap`. Il mondo, lo slot in memoria e le richieste di viaggio sono sostituti di prova. Restano da verificare con UE 5.6 gli attori presenti nei livelli e nel pacchetto, la raggiungibilità fisica con collisioni reali, il testo visibile sullo schermo, i tasti, il viaggio effettivo e il rientro da un salvataggio binario dopo la chiusura del processo. Nessuna build, rigenerazione o partita osservata.
