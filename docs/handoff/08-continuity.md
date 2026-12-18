# 08 · Lotto E · Dalla Prima Discesa ai quattro epiloghi

17 dicembre 2026. Ramo locale `feature/08-continuity` dalla copia di prova Game `a2acc859a0e3de3af0668a48db86a3005fd67242`. Codice e prove `0098092d98cee303b5b4c8ed3ea3d0937cbbc2a0`. La base cloud è `863c0e1`. Verifiche sui metodi di questa versione con i sei innesti precedenti. Il bundle locale di Prima Discesa a `d4d3aa3` non è disponibile per il confronto.

## Modifiche e dipendenze

- In `Source/Eidolon/Quest/Route/EidolonCampaignRoutePort.h`, `AcceptsDescent` legge le ricevute del sottosistema. Per il capitolo 4 servono i tre capitoli risolti, l'incontro con Riven, il cursore finale, Noah presente e il ricordo della famiglia. Accetta il primo piano implicito nel tutorial, con obiettivo 0 e contatore Abisso 0. Soltanto il Guardiano porta l'obiettivo a 1 e il contatore a 100. Al 90 la parola e il relativo ricordo devono corrispondere.
- `EidolonRouteAbyssGameMode.cpp` applica la verifica quando il giocatore interagisce nei piani del modulo 08. Per 00 è disponibile la stessa chiamata in sola lettura, `FEidolonCampaignRoutePort::AcceptsDescent(*Campaign)`, prima del viaggio dal capitolo 4 a un piano dell'Abisso. Il prologo e i piani 1–21 restano a integrazione. Conservare la logica di ripresa di Valdris già separata nella patch 02.
- `EidolonCampaignRoute.h`, `EidolonCampaignRoutePort.h` e `EidolonCampaignRouteGameMode.cpp` distinguono una ripresa valida da una nuova azione. Il controllo richiede le ricevute contigue dei capitoli precedenti e rifiuta quelle future, battute fuori ordine, prerequisiti mancanti e finali incoerenti. Una ricarica respinta conserva lo stato in memoria. La scelta salvata rimane consultabile e blocca nuove azioni.
- `EidolonCampaignRouteTests.cpp` estende l'automazione UE `Eidolon.Campaign.RouteSerialization` a quattro scelte da un unico salvataggio serializzato dopo Aurelion. Il test nativo parte da una fixture post-Guardiano e richiede UE 5.6. Non eseguito.
- `tests/route_campaign.cpp` e `tests/route_packages.py` aggiungono il rifiuto della storia interrotta e verifiche statiche sui punti di chiamata nel prologo, compresi Riven e l'avviso alla Gilda. Lo schema 1, i comandi, i dati narrativi e i sei file comuni del lotto precedente rimangono invariati.

## Riprodurre dal tree combinato

Su Linux con Python 3 e GCC C++17, dalla radice Game con gli innesti già applicati in una copia di prova.

```bash
set -eu
python3 scripts/validate_source.py
python3 -B scripts/create_authored_campaign_maps.py --validate
python3 -B tests/route_packages.py -v
python3 -B tests/continuity/run.py
python3 -B tests/continuity/run.py --sanitize
out=$(mktemp -d)
for src in tests/*.cpp; do
  exe="$out/$(basename "$src" .cpp)"
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "$src" -o "$exe"
  "$exe"
done
for src in tests/route*.cpp; do
  exe="$out/$(basename "$src" .cpp)-asan"
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g "$src" -o "$exe"
  "$exe"
done
```

La prova `tests/continuity/run.py` compila in una directory temporanea i metodi del sottosistema presenti nel checkout, il registro degli interlocutori, i sette callback del personaggio e il GameMode dei capitoli 4–26. Legge il manifest IT e le posizioni del generatore. Cambiamenti alle dichiarazioni, agli eventi o ai confini dei metodi possono richiedere un aggiornamento della fixture. I controlli non saltano i test se manca Unreal.

`journey.h` parte quattro volte da uno slot assente. Gli eventi di prologo e Abisso vengono forniti dalla fixture ai metodi esistenti. Dal ritorno alla Gilda si invocano anche i callback del personaggio, il controllo del bersaglio, i comandi di viaggio, lo spawn e la notifica di sconfitta del GameMode. `transport.h`, `scene.h` e `slot.h` sostituiscono tipi e servizi del motore, attori, visibilità, pacchetti e persistenza. I dati di prova esistono solo in memoria. Le mappe non vengono caricate e i combattimenti sono eventi deterministici. Non si misura l'efficacia del combattimento o la navigabilità fisica.

## Risultati standalone

| Epilogo | Scritture negate, ripetute e rilette | Obiettivi facoltativi | Noah presente |
| --- | ---: | --- | --- |
| custodian | 494 | omessi | sì |
| origin | 494 | omessi | no |
| guild | 494 | omessi | sì |
| freedom | 499 | recuperati dopo Aurelion | sì |

In ogni percorso 26 capitoli consecutivi, 100 piani dell'Abisso con il primo tutorial, 100 Giganti, 100 piani della Scala, 44 battute obbligatorie dal ritorno alla Gilda ed epilogo distinto. Il confronto copre tutti i 29 campi SaveGame dopo errore e rilettura. Una nuova istanza riparte a ogni cambio di capitolo nella seconda parte e dopo ogni azione del 26. Le corruzioni vengono iniettate in copie dello slot. Sono verificati anche lo slot illeggibile, il ritorno alla superficie interrotto, il bersaglio sbagliato, l'ostacolo, l'attore mancante, la sconfitta duplicata e il viaggio verso un pacchetto assente.

Suite riuscite con GCC 14.2 e Python 3.12.14, 24 eseguibili C++17 preesistenti, 4 controlli Python e la prova di continuità. ASan e UBSan sulle tre suite route e sulla prova di continuità. Tre errori introdotti singolarmente in una copia temporanea sono stati intercettati con asserzioni, dialogo remoto, omissione della ricevuta 17, scelta sempre 1.

## Verifiche ancora aperte

Il controllo UE obbligatorio e il generatore senza `--validate` sono terminati con stato 1. Mancano UE e il modulo Python `unreal`. PowerShell assente, stato 127. Nessuna compilazione Unreal, esecuzione di automazioni native, serializzazione UE, cook, build Win64 o partita osservata.

Su un sistema Win64 autorizzato con UE 5.6, eseguire i comandi e il percorso di `docs/handoff/08-campaign-route.md`. Controllare il risultato di `Eidolon.Campaign.RouteSerialization`. Avviare `Saved/DistributionCampaignPrototype/Windows/Launch-Campaign-Prototype.bat` e usare salvataggi di prova isolati. Riprendere prima e dopo il ritorno in superficie, Riven, l'avviso alla Gilda, A002, la parola del 90 e il Guardiano. Nel capitolo 26 provare l'offerta da lontano e poi al segnale 6, il boss, una scrittura fallita e la scelta con 1–4 o croce direzionale. Ripetere da copie pre-scelta, controllare i quattro epiloghi al riavvio e un tentativo di seconda scelta. Verificare separatamente il file corrotto all'avvio. Il caricamento iniziale del sottosistema e l'atomicità su disco restano fuori dalla garanzia della fixture.
