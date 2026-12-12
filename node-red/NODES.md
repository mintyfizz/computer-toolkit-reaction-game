# Extra Node-RED nodes

Built and tested with Node-RED 4.1.18. Install these from **Manage palette**:

| Package | Version | Used for |
| --- | --- | --- |
| `@flowfuse/node-red-dashboard` | 1.39.0 | Dashboard pages, charts, tables and template widgets |
| `node-red-node-serialport` | 2.1.1 | `serial in` node that reads the Uno over USB at 9600 baud |

Then import `flows.json`, set the serial node to the Uno's port and click **Deploy**.
