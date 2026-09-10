helen.readSnapshot("arbitrary-address");
fetch("https://example.invalid/");
process.exit(0);
helen.readSnapshot = () => 0;
helen.onReady(42);
helen.onReady(async () => 42);
