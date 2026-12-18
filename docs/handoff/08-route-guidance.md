# 08 · Orientamento IT/EN prima e dopo il checkpoint

17 dicembre 2026. Ramo locale `feature/08-route-guidance` da Game `4d25ad7b48cfe7d85a725af6b029a60ec0debdff`. Modulo `b6067fe5c7f6d1e7fb4fce243c6b9bd981cd16bb`, prova separata `11ac1c297b88fdb84650d9dd0304cb74448b40c8`. Responsabile 08.

## Cambiamenti nel modulo

Le stazioni di F hanno già un numero visibile previsto dal generatore. Restava un problema al rientro da checkpoint. Per 16 delle 44 battute obbligatorie il suggerimento aggiungeva solo “Ascolta” o “Listen” al comando e al numero. `Quest/Route/EidolonCampaignRouteText.h` distingue ora i nove ruoli che mancavano. I 28 richiami a personaggi già nominati restano invariati. Edran al capitolo 6 usa due azioni facoltative, fuori dalle 44 battute.

| Cap. | Punto | Tag dopo `route_target_` | Indicazione IT | Indicazione EN |
| --- | --- | --- | --- | --- |
| 5 | 3 | hunters | Cacciatori | Hunters |
| 8 | 6 | aureth | Ascolta ad Aureth | Listen in Aureth |
| 10 | 5 | vareth_camp | Campo di Vareth | Vareth camp |
| 11 | 4 | observatory | Osservatorio | Observatory |
| 14 | 4 | heart_record | Resoconto dell'archivio | Archive record |
| 15 | 3 | erased_names | Nomi cancellati | Erased names |
| 20 | 4 | fracture | Frattura | Rift |
| 23 | 5 | stair_gate | Ingresso della Scala | Stair entrance |
| 25 | 5 | battlefield | Campo di battaglia | Battlefield |

I suggerimenti di `route_heart` e `route_survivor` indirizzano al resoconto e all'incontro senza annunciarne la scoperta. Le battute dell'archivio e della bambina compaiono ancora al punto previsto. In `Quest/Route/EidolonCampaignRouteGameMode.cpp`, `GetNarrative()` indica Valdris nel capitolo 22 fino alla registrazione di `route_noah_passage`. La stanza di Noah al punto 2, il passaggio al 4 e il ritrovamento al 5 sono già in scena. Dopo il passaggio tornano titolo canonico e regione del manifest. Nessun nuovo flag, dialogo, sistema di diario o widget.

## Prova mirata

Da Game, Python 3.12 e GCC 14 su Linux.

```bash
python3 scripts/validate_source.py
python3 -B tests/continuity/guidance.py --report /tmp/eidolon-guidance.tsv
```

`guidance.py` riusa le fixture di continuità e rientro. Compila il getter base e i metodi del GameMode di percorso. La selezione delle stringhe dal JSON riproduce i campi del loader IT/EN. La lingua, il caricatore, il mondo e lo slot sono servizi di prova. `guidance.h` verifica le etichette dei 100 ID del mapping F nelle due lingue. Il controllo statico usa le categorie per i finali. Gli alleati alternativi non sono stati incontrati tutti in una partita.

Un solo prefisso di preparazione, dalla fixture di capitolo 4 alla scelta ancora aperta, produce 70 checkpoint per lingua. Le ricevute obbligatorie intermedie, inclusi i combattimenti, sono preparate con il port di produzione. La prova non seleziona alcun finale. Campiona l'ingresso dei 23 capitoli, le 44 battute obbligatorie e le tappe aggiuntive del 22 e del 26. Alcuni ingressi sono già battute. Per ciascun campione confronta titolo, indicazione alla partenza e testo vicino all'attore al rientro. Richiede il silenzio lontano dal punto, verifica il ruolo, il numero, la destinazione e l'assenza di scritture. Al 26 Libertà resta nascosta con obiettivi facoltativi mancanti.

Il validatore e la prova standalone sono riusciti. Nei 140 record IT/EN cambiano 36 suggerimenti e quattro titoli rispetto alla base. Invariati tutti gli ID, ruoli, punti, testi in prossimità e obiettivi condivisi. `shared_objective` consente di vedere il problema residuo descritto sotto. L'esito positivo riguarda le verifiche del modulo 08.

## Dipendenza aperta per 00, 05 e 07

Non è stato individuato un journal separato nel sorgente esaminato. `UEidolonCampaignSubsystem::CurrentChapter()` restituisce ai Blueprint l'intera definizione, incluse le battute future. `EidolonArenaHUD.cpp` righe 29–31 usa i tre getter della scena, ma alla riga 37 disegna direttamente `Chapter.Objective`. Alla riga 40 l'avviso facoltativo dipende solo dal capitolo 6 o 20. Il prefisso “Act / Chapter” del getter base resta inglese anche con testi italiani. Nessuno di questi file è nel delta.

**Il testo complessivo dell'HUD può ancora anticipare gli eventi.** Il file di verifica è un TSV con l'obiettivo completo separato dalle uscite del GameMode. Per riprodurre filtrare le righe indicate anche in inglese.

| Cap. e azione | Cosa compare nell'obiettivo condiviso | Verifica richiesta al responsabile |
| --- | --- | --- |
| 4 · `route_guild_door` | Raggiungere il piano 100 e sconfiggere il Custode già battuto | Dare priorità al rientro in Gilda quando è presente la ricevuta del Custode. |
| 5 e 9 · `route_first_giant`, `route_titan` | Provenienza dei mostri prima degli scontri | Separare la caccia iniziale da ciò che si scopre dopo la vittoria. |
| 10 · `route_dialogue_10_0` | Scomparsa di Vareth prima del soccorso | Verificare il testo prima della seconda battuta al campo. |
| 14 e 19 · `route_heart`, `route_survivor` | Furto del Cuore, identità della bambina e Oblio | Evitare l'esito anticipato nella riga bianca, anche dopo il caricamento. |
| 22 · `noah_disappeared` | “Ritrova Noah dopo che il mondo lo ha dimenticato.” / “Find Noah after the world forgets him” | Prima della scoperta mostrare solo la ricerca nella stanza. Verificare lo stesso stato dopo R / Y. |
| 24 · `route_elyria` | Origine prima dell'incontro | Far rivedere la formulazione a narrativa. |

La definizione grezza non va usata come elenco delle scoperte del giocatore. L'eventuale modifica alla riga condivisa richiede coordinamento con 00. Nella copia con UE 5.6 osservare i tre campi e l'obiettivo sullo schermo, cambiare lingua al riavvio, verificare leggibilità e prossimità nei livelli reali e riprovare con SaveGame su disco. Qui mancavano editor e mappe. Nessuna build, partita, rigenerazione o prova visiva eseguita.
