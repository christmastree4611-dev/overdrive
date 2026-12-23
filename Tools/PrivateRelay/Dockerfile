FROM mcr.microsoft.com/dotnet/sdk:8.0 AS build
WORKDIR /src
COPY PrivateRelay.csproj Program.cs ./
RUN dotnet publish PrivateRelay.csproj -c Release -o /app --nologo

FROM mcr.microsoft.com/dotnet/aspnet:8.0
WORKDIR /app
COPY --from=build /app ./
# Deploy behind a managed HTTPS/WebSocket proxy with TLS termination.
ENV OD_RELAY_PROXY=1 PORT=10000
USER app
EXPOSE 10000
ENTRYPOINT ["dotnet", "AuroraRooms.dll"]
