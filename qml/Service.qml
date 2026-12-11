pragma ComponentBehavior: Bound

import QtQml

import Kode.Sdk
import KodePlugins.Konsoll

// The plugin's service, made on its first command: Show Terminal, New
// Terminal (View) and Open in Terminal (the sidebar's right-click menu), each
// in the active window's Terminal page, its terminal focused; konsoll.run, a
// script another plugin gives (Workspace.runCommand()).
PluginService {
    id: service

    function showIn(tabs: TerminalTabs) {
        tabs.askFocus();
        service.Plugin.showPage("TerminalPage");
    }

    Command {
        name: "konsoll.show"
        onTriggered: {
            const tabs = Terminals.at(Workspace.folder);
            if (tabs.count === 0)
                tabs.add();
            service.showIn(tabs);
        }
    }
    Command {
        name: "konsoll.new"
        onTriggered: {
            const tabs = Terminals.at(Workspace.folder);
            tabs.add();
            service.showIn(tabs);
        }
    }
    // Another plugin's script in a new tab (Workspace.runCommand(): the Agents' sign-in).
    Command {
        id: runScript

        name: "konsoll.run"
        onTriggered: {
            const tabs = Terminals.at(Workspace.folder);
            if (tabs.run(runScript.target))
                service.showIn(tabs);
        }
    }
    Command {
        id: openHere

        name: "konsoll.openHere"
        onTriggered: {
            Terminals.at(Workspace.folder).openAt(openHere.target);
            service.Plugin.showPage("TerminalPage");
        }
    }
}
