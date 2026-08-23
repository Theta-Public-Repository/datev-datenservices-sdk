# C# SDK (`Datev.Sdk`)

Requires [.NET 8 SDK](https://dotnet.microsoft.com/).

```bash
cd csharp
dotnet build src/Datev.Sdk/Datev.Sdk.csproj
dotnet test tests/Datev.Sdk.Tests/Datev.Sdk.Tests.csproj
```

Sample:

```bash
set DATEV_CLIENT_ID=...
set DATEV_CLIENT_SECRET=...
dotnet run --project examples/ConnectSample
```
