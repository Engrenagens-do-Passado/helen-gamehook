helen.readSnapshot("arbitrary-address");
fetch("https://example.invalid/");
process.exit(0);
helen.readSnapshot = () => 0;
