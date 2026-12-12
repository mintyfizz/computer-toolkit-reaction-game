# Extra Node-RED nodes

Node-RED 4.1.18 runs from this folder. `Start.command` installs everything below with `npm ci`, using the versions pinned in `package.json`.

| Package | Version | Used for |
| --- | --- | --- |
| `@flowfuse/node-red-dashboard` | 1.39.0 | Dashboard pages, charts, tables and template widgets |
| `node-red-node-serialport` | 2.1.1 | `serial in` node that reads the Uno over USB at 9600 baud |

To use another Node-RED installation, install both packages from **Manage palette**, import `flows.json`, set the serial node to the Uno's port and click **Deploy**.
