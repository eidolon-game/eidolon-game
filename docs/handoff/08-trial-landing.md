# Trial08 · Rilascio del muro e ripresa

**08 → 00 e collaudo** · 18 dicembre 2026 · Ramo locale `feature/08-trial`. Da Game `b13cfad3a83a00c3b3138e74a0bd8bb2578c55ef` a `ef9205325959aea28b28df4832c712c2e536bbed`. Docs da `2d8074b`, prenotazione `9acbae1`. Confermati rami e PR. Restano valide le responsabilità della consegna Trial08. Nessuna modifica al controller comune, alle mappe, alla campagna, al formato dei salvataggi o al candidato Windows.

**Caso riprodotto nella fixture.** La seconda piattaforma inizia a X = 5.200 cm. Il rilascio automatico avviene a 5.350 cm. Con l'ultimo contatto a 5.221,67 cm, rilascio dell'input e atterraggio a 5.421,67 cm, la base restava nella fase di attraversamento. Indicava di saltare fra le due linee ormai irraggiungibili dall'altro lato.

**Correzione.** In `Source/Eidolon/Quest/Trial/EidolonTrialRules.h` il rilascio manuale conserva l'attraversamento se l'ultimo campione sostenuto è almeno al bordo opposto e la corsa sul muro copre i 14 m del varco. Serve ancora atterrare. Se il personaggio arriva per inerzia dopo aver perso il contatto prima del bordo, `EidolonTrialGameMode.cpp` indica in IT/EN come tornare al punto 1 con R o Y. La ripartenza da vivo non certifica la prova di morte.

| Frequenza dei campioni | Ultimo contatto valido → checkpoint 2 | Ultimo contatto prematuro → riprova al punto 1 |
| --- | --- | --- |
| 30 Hz | 5.221,67 cm | 5.196,67 cm |
| 60 Hz | 5.225,00 cm | 5.187,50 cm |
| 120 Hz | 5.225,83 cm | 5.194,58 cm |

**Prove.** In `tests/trial/probe.h` la regressione fallisce sulla base. Passano i sei casi, il percorso precedente e le verifiche di memoria anche dopo riapplicazione su sorgenti Trial08. Le copie da Game `f8cee09` e `863c0e1` con i prerequisiti della prima consegna danno lo stesso esito standalone. Applicare `Eidolon-08-Trial-atterraggio.patch` **dopo** la patch Trial08 iniziale, SHA-256 del solo incremento `4271cf7f39eafbf25150ff32e3d33b54af69ff88bd2ec7973bdf7ae07d3f0899`.

```bash
python3 -B scripts/validate_source.py
python3 -B scripts/create_trial_08.py --validate
python3 -B tests/trial/verify.py
python3 -B tests/trial/verify.py --sanitize
```

**Passo UE.** Con registrazione della camera e log attivo, provare il rilascio poco prima e poco dopo il bordo, poi il comando mantenuto. Controllare ripristino della gravità e disponibilità del mostro dopo atterraggio. Qui sono simulati movimento, collisioni, controller ed editor. Nessuna prova del motore, delle animazioni, dei 15 secondi o della durata complessiva.
