# Power distribution

The developer reports a roughly 7 V battery and separate buck converters for 5 V and 3.3 V. Exact battery chemistry, full-charge voltage, converter ratings and rail assignments are not verified.

```mermaid
flowchart LR
 B[Battery] --> F[5 V buck]
 B --> T[3.3 V buck]
 F --> A[Loads: verify ratings]
 T --> C[Logic loads: verify ratings]
 B -. motor supply: verify actual wiring .-> M[Motor driver VM]
```

This is a conceptual distribution diagram, not a verified wiring prescription. Do not connect motor VM to the battery unless motor and driver voltage/current ratings permit it. Confirm the actual rail used for each module. Avoid tying 5 V and 3.3 V outputs together or backfeeding USB power. Ensure common ground, appropriate I²C pull-ups to a compatible logic voltage, adequate converter current for peak loads, and local decoupling. Measure rails before connecting electronics, then check voltage sag during motor startup. Use a suitable protected battery and charger for its chemistry. No current budget or runtime has been measured.
