<div align="center">

<img src="dist/icons/app_large@2x.png" width="128" alt="Volume Mixer for Discord Icon">

# Volume Mixer for Discord – Stream-Deck-Plugin

**Stell die Lautstärke jeder Person in deinem Discord-Sprachchat direkt am Stream Deck ein.**

[English](README.md) · Deutsch

</div>

---

## Was das Plugin kann

- 🔊 **Lautstärke pro Person** – Leute im Sprachkanal lauter oder leiser stellen, ideal mit den Drehreglern des **Stream Deck +**
- 🔇 **Jede Person stummschalten** mit einem Tastendruck
- 🟢 **Sehen, wer spricht** – die Taste leuchtet, solange jemand redet
- 🎙️ **Eigenes Mikrofon und Ton aus** auf einer Taste
- 🧩 **Für alle Decks** – Standard, Mini, XL, Mobile, Neo, Stream Deck + und Stream Deck + XL, unter Windows 10/11 und macOS 14.4+ (Stream Deck 7.6 oder neuer, auch 8.0)
- ℹ️ **Neo-Infobar** zeigt, wer gerade spricht
- 🌍 **Verfügbar auf** Englisch, Deutsch, Spanisch, Französisch, Italienisch, Portugiesisch, Polnisch, Niederländisch, Japanisch, Koreanisch und Chinesisch

![Screenshot](etc/sshot.png)

## Installation

1. Lade die neueste `.streamDeckPlugin`-Datei aus den [Releases](../../releases) herunter und doppelklicke sie.
2. Leg die Aktion **Volume Mixer** auf eine Taste.
3. Richte einmalig deine eigene Discord-App ein (dauert zwei Minuten), siehe unten.

> **Du kommst von Danols ursprünglichem Discord Volume Mixer?** Installiere dieses Plugin, **bevor** du das alte entfernst: Beim ersten Start übernimmt es Client-ID, Secret und Discord-Anmeldung, du musst nichts neu einrichten. Danach das alte Plugin deinstallieren und die Tasten einmal neu aufs Stream Deck ziehen (Stream Deck sieht das als neues Plugin).

### macOS: Plugin wird blockiert

Die macOS-Version ist nicht von Apple signiert und notarisiert (warum, steht unter [Unterstützen](#unterstützen)). Blockiert macOS sie, etwa mit der Meldung, dass Apple sie nicht auf Schadsoftware prüfen kann, oder bleiben die Tasten leer:

1. Öffne **Systemeinstellungen → Datenschutz & Sicherheit**, scrolle nach unten zum Hinweis, dass das Plugin blockiert wurde, und klicke auf **Trotzdem öffnen**. Bestätige mit deinem Passwort oder Touch ID.
2. Gibt es dort keinen Hinweis, entferne im Terminal die Download-Markierung und starte die Stream-Deck-App neu:
   ```sh
   xattr -dr com.apple.quarantine ~/Library/Application\ Support/com.elgato.StreamDeck/Plugins/com.n3ckarmann.volumemixer.sdPlugin
   ```

Die Plugin-Dateien werden ausschließlich von GitHub Actions aus dem Code in diesem Repo gebaut.

## Discord-App einrichten

Discord erlaubt nur selbst registrierten Apps, deinen Sprachchat zu steuern. Deshalb braucht jede Person ihre eigene (kostenlose) Discord-App:

1. Öffne das [Discord Developer Portal](https://discord.com/developers/applications) mit **demselben Konto, das du in der Discord-App nutzt**, und geh links auf **Anwendungen**.

   <img src="etc/setup/1-applications.png" width="200" alt="Anwendungen">

2. Klicke oben rechts auf **App erstellen**.

   <img src="etc/setup/2-create-app.png" width="150" alt="App erstellen">

3. Gib einen beliebigen Namen ein, setz den Haken bei den Nutzungsbedingungen und klicke auf **Erstellen**.
   - Der Name darf **nicht das Wort „Discord“ enthalten**, das lehnt Discord ab.

   <img src="etc/setup/3-new-app.png" width="400" alt="Neue Anwendung erstellen">

4. Öffne links **OAuth2**:
   - Trag unter **Weiterleitungen** `http://localhost:1337/callback` ein und speichere die Änderungen.
   - Kopiere die **Client-ID**.
   - Der **geheime Client-Schlüssel** ist versteckt: Klick auf **Geheimen Schlüssel zurücksetzen** und kopiere den neuen Schlüssel sofort (Discord zeigt ihn nur einmal an).

   <img src="etc/setup/4-oauth2.png" alt="OAuth2-Einstellungen">

5. Füge beides in den Einstellungen der Volume-Mixer-Taste ein. Die Werte sind verdeckt, mit dem 👁 Auge kannst du sie anzeigen.
6. Drück die Taste und klicke im Discord-Fenster auf **Autorisieren**. Fertig!

Behandle den geheimen Schlüssel wie ein Passwort und gib ihn nicht weiter.

## Was die Tasten anzeigen

| Text auf der Taste | Bedeutung | Was tun |
| :--- | :--- | :--- |
| `EINRICHTUNG NÖTIG` | Client-ID oder Secret fehlt | Beides in den Tasteneinstellungen eintragen |
| `DISCORD LÄUFT NICHT` | Die Discord-App ist geschlossen | Discord starten, das Plugin verbindet sich von selbst |
| `DISCORD NOCH NICHT BEREIT` | Discord startet noch | Kurz warten |
| `IN DISCORD FREIGEBEN` | Discord zeigt ein Freigabe-Fenster | In Discord auf **Autorisieren** klicken |
| `ABGELEHNT – DRÜCKEN ZUM WIEDERHOLEN` | Freigabe abgelehnt oder Zeit abgelaufen | Taste drücken und in Discord freigeben |
| `CLIENT-ID PRÜFEN` | Discord akzeptiert die Client-ID nicht | ID prüfen; die App muss zu dem Konto gehören, das du in Discord nutzt |
| `SECRET PRÜFEN` | Discord akzeptiert das Secret nicht | Secret im Developer Portal zurücksetzen und neu eintragen |
| `WARTE AUF INTERNET` | Discord-Server nicht erreichbar (z. B. direkt nach dem Hochfahren) | Nichts, es verbindet sich automatisch |
| `NIEMAND IM KANAL` | Du bist allein oder in keinem Sprachkanal | Einem Sprachkanal beitreten |

Die Tasten **Volume Mixer**, **Mikrofon** und **Ton aus** werden abgedunkelt, solange das Plugin nicht verbunden ist, und zeigen einen kurzen Status: rot `DISCORD AUS`, wenn Discord geschlossen ist, gelb beim Verbinden oder wenn du noch freigeben musst. Sobald du Discord startest, verbindet sich das Plugin innerhalb weniger Sekunden.

Achte außerdem darauf, dass Discord und die Stream-Deck-Software **ohne** Administratorrechte laufen.

### Log senden

Leg eine leere Datei `clog.txt` in `%appdata%\Elgato\StreamDeck\Plugins\com.n3ckarmann.volumemixer.sdPlugin\` an (macOS: `~/Library/Application Support/com.elgato.StreamDeck/Plugins/com.n3ckarmann.volumemixer.sdPlugin/`), wiederhole das Problem und hänge die Datei an ein [Issue](../../issues) an. Lösch sie danach wieder, sie wächst sonst immer weiter.

## Selbst bauen

Siehe [englische Anleitung](README.md#building-from-source).

## Wie dieser Fork entsteht 🤖

Ganz offen: Dieser Fork wird **gevibecodet**. Der Maintainer beschreibt, was sich ändern soll, und testet alles auf echter Hardware. Code, Icons und Übersetzungen schreibt ein KI-Coding-Assistent ([Claude Code](https://claude.com/claude-code)). Jede Änderung wird trotzdem vor einem Release gebaut und getestet, und die komplette Historie ist in den Commits öffentlich.

Wenn dir etwas komisch vorkommt, mach gern ein [Issue](../../issues) auf. Fehlermeldungen sind sehr willkommen. Jeder Fehler wird ein Issue und in einer neuen Version behoben, siehe [CONTRIBUTING.md](CONTRIBUTING.md#deutsch).

## Unterstützen

Damit macOS das Plugin ohne Warnung öffnet, muss es mit einem Apple-Developer-Konto signiert und notarisiert werden. Das kostet 99 € im Jahr. Das Plugin ist kostenlos und ein Hobbyprojekt. Wenn es dir hilft und du meine Arbeit unterstützen möchtest, freue ich mich sehr darüber, und vielleicht reicht es irgendwann für signierte Pakete: [ko-fi.com/n3ckarmann](https://ko-fi.com/n3ckarmann)

## Credits

Erfunden und gebaut hat dieses Plugin **[Danol (Daniel Čejchan)](https://github.com/CZDanol)**. Das [Original-Projekt](https://github.com/CZDanol/StreamDeck-DiscordVolumeMixer2) samt den Bibliotheken [QtStreamDeck2](https://github.com/CZDanol/QtStreamDeck2) und [QtDiscordIPC](https://github.com/CZDanol/QtDiscordIPC) ist seine Arbeit. Seit er die Entwicklung 2024 beendet hat, wird das Plugin hier als Community-Fork weitergeführt. Danke, Danol!

- **Danol** – ursprünglicher Autor
- **[Krabs](https://github.com/krabs-github)** – Profile für das XL und Tests des Original-Plugins
- **n3ckarmann** – Maintainer dieses Forks (gevibecodet mit Claude Code)
- Gebaut mit [Qt 6](https://www.qt.io/) (LGPLv3)

Icons und App-Icon wurden für diesen Fork neu gestaltet und sind Teil des Projekts (GPLv3).

## Lizenz

[GNU General Public License v3.0](LICENSE.md), wie das Original-Projekt.

<sub>Nicht mit Discord Inc. oder Elgato/Corsair verbunden. Discord ist eine Marke der Discord Inc.</sub>
