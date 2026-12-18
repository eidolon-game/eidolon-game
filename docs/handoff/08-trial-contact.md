# Trial08 · Balzo della Zecca e ripresa al punto 2

18 dicembre 2026 · 08 → Integrazione e collaudo. Ramo locale `feature/08-trial`. Game da `aa6fd39d30de06e1701cc24fe0d21d1a7d3c18d5` a `4f9fa5253f41f3107b939317c7c70e64ce24fd54`. Docs da `e9fe338`, prenotazione `108358a`. Rami e PR di Game, Docs e Tools ricontrollati. Solo test di 08. Nessun cambiamento alle regole di gioco, ai salvataggi, agli asset o al candidato di 19.

## Cosa copre la prova

La suite `tests/ossuary_tick.cpp` verifica già la regola del singolo impatto. In `tests/trial/host.h` il sostituto di AddActorWorldOffset ignorava l’esito di collisione. Ora il test può consegnargli un singolo ostacolo o bersaglio, separato dalla traccia di visibilità. La fixture attende il balzo deciso dal codice della Zecca. Il calcolo del danno e il passaggio da morte a ripartenza usano i metodi del checkout. In `tests/trial/verify.py` sono verificate anche le associazioni di F e LB e il rilascio o annullamento della parata.

`tests/trial/probe.h` prosegue dall’atterraggio riuscito con campioni a 60 Hz. Il personaggio non ha ancora ottenuto il riconoscimento di ripresa dopo morte. Il test raggiunge il punto 2, usa E / X e osserva quanto segue.

| Evento | Risultato standalone |
| --- | --- |
| Ostacolo durante il balzo | Nessun danno, recupero da mancato impatto |
| Contatto in schivata con Q / B | Salute a 100, nessun altro danno durante il recupero |
| Contatto in parata con F / LB | Salute a 96,25 e 12 punti di stamina spesi per parare |
| Attacco leggero di Kael | La Zecca perde 20 punti di salute |
| Sette contatti successivi senza difesa | 15 danni ciascuno fino all’esaurimento dei punti rimasti. Dopo sei rimangono 6,25 punti. Il settimo sconfigge Kael |
| R / Y, poi E / X | Kael riappare al segnale `trial_monster` con salute piena. Vecchia Zecca rimossa, nuova Zecca a salute piena, nessun passaggio al drago o credito di campagna |

## Riproduzione

Per chi ha già il lotto Zecca usare solo `Eidolon-08-Trial-contatto.patch`. SHA-256 `7708f9a433335cb22fbfa2eaf1e08d98048e04931f259ef5f538d6cabf330b7f`. Partendo da Game `f8cee09` applicare prima `Eidolon-08-Trial-Zecca-completa.patch`. Stesso log dopo riapplicazione su entrambe le basi.

```bash
git apply --check "$PATCH"
git apply "$PATCH"
python3 -B scripts/validate_source.py
python3 -B scripts/create_trial_08.py --validate
python3 -B tests/trial/verify.py
python3 -B tests/trial/verify.py --sanitize
out=$(mktemp -d)
c++ -std=c++17 -Wall -Wextra -Werror -pedantic tests/ossuary_tick.cpp -o "$out/tick"
"$out/tick"
```

Passano validatori, suite regole e callback C++ standalone anche con ASan e UBSan per Trial08. Controprova su copia temporanea, omettendo nel solo servizio sostitutivo ApplyDamage la consegna dei colpi da 15 punti. Il test fallisce sul controllo congiunto di salute e stamina come atteso.

**Prossimo passo UE.** Sul livello QA `/Game/Eidolon/QA/Trial08` verificare con 00 la collisione reale della Zecca, con e senza schivata o parata, e il ritorno al punto 2 dopo la sconfitta. Confermare il ripristino del controllo e delle due barre di salute e l’assenza di doppio danno. Il test inietta un esito di contatto, senza fisica Unreal né input da dispositivi. Nessun risultato su animazione, rig, durata dei 15 secondi o sequenza di circa 15 minuti. Build Windows e ambienti restano a 19.
