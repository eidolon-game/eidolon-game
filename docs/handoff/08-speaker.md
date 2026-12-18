# 08 · Il ricordo al piano 90 e il ritorno alla Gilda

18 dicembre 2026. Ramo `feature/08-campaign-recovery`. Game `6f087ba9c5aae518665b2eddb16f6250d4400c1c` → `e55696aef37773aa13a1f729a4fa9c6a12551408` per codice e prova. Docs da `9e85dda`, prenotazione `933ddbf` aggiornata a `9506486`. Tools `fbe3975` invariato. Nessuna PR.

Il piano 90 usa il punto centrale per avviare lo scontro, salvare la parola della creatura e infine aprire il passaggio. Sulla base, se mancava il punto di comparsa, E / X riproponeva la stessa indicazione. Due configurazioni incompatibili causavano comunque un tentativo di comparsa. In una, segnale e comparsa erano lo stesso attore. Nell'altra, il segnale aveva perso il proprio tag dopo il caricamento.

Ora `Source/Eidolon/Quest/Route/EidolonRouteAbyssGameMode.cpp` verifica che `abyss_090_encounter` identifichi ancora il segnale registrato prima di ogni conferma. Richiede un punto `abyss_090_spawn` valido e distinto solo per avviare lo scontro. Un errore di mappa viene indicato in IT/EN. Il suggerimento esplicita quando salvare il ricordo e quando aprire il passaggio. Il testo canonico «Ricorda.» rimane invariato.

| Stato confermato | Revisione Abisso | Ripresa |
| --- | ---: | --- |
| Piano 89, senza parola | 89 | La creatura va affrontata. Se la prima scrittura fallisce, nello stesso incontro è possibile ritentarla |
| Piano 89, memoria `abyss_ricorda` | 90 | Al segnale centrale si apre il passaggio senza ripetere lo scontro. Un errore di scrittura conserva la memoria e il cancello chiuso |
| Piano 90, memoria confermata | 91 | Uscita verso `AbyssFloor091`. Nessun XP aggiuntivo per il ricordo |

## Prova standalone eseguita

Dalla radice Game della copia combinata, con C++17 e Python 3.

```bash
set -e
python3 -B tests/continuity/guardian_return.py
python3 -B tests/continuity/guardian_return.py --sanitize
python3 -B scripts/create_route_abyss.py --validate
python3 -B tests/route_packages.py -v
python3 -B scripts/validate_source.py
out=$(mktemp -d)
for t in abyss_progression route_abyss; do
  c++ -std=c++17 -Wall -Wextra -Werror -pedantic "tests/$t.cpp" -o "$out/$t"
  "$out/$t"
done
```

In `tests/continuity/guardian_return.py` e `.h` un solo checkpoint iniziale rappresenta la fine del 21. Si carica lo stato precedente a ogni piano e si usano i punti dei generatori, i metodi del personaggio, la classe base dei dungeon e i GameMode 08. Superati i 79 piani in ordine, la leva al 70, entrambe le scritture prima negate e poi confermate al 90, il Custode e il ritorno alla Gilda. Le 80 scritture riuscite prima della Gilda comprendono il ricordo e il completamento dei 79 piani. Provate a parte una ricevuta incompatibile, la porta della Gilda e la ripresa alla prima battuta. Riusciti anche ASan e UBSan, i due eseguibili delle regole, i sei controlli del manifest di packaging e i validatori. Nessun finale rieseguito.

## Collaudo aperto

Per 00, 17 e 20 su UE 5.6 autorizzato. Avviare il launcher della campagna con uno slot isolato e raggiungere il 90. Prima dello scontro non deve comparire la parola. Negare la prima scrittura, ritentare sul segnale e riavviare prima dell'apertura del cancello. Verificare che il ricordo sia presente, che la creatura non ricompaia e che l'apertura avvenga solo dopo la seconda conferma riuscita. In una copia di prova controllare anche un tag mancante o doppio e il ripristino del segnale originale. Proseguire al 91, poi al Custode e alla Gilda.

La prova sostituisce fisica, attori, danni, viaggio e disco. Non verifica l'eseguibile, la raggiungibilità fisica o i salvataggi binari. I livelli sono provvisori. Nessuna rigenerazione, modifica allo schema, al prologo o alla classe dei dungeon. Il produttore `d22cbb0` rimane esterno alla copia di collaudo.
