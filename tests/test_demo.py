import subprocess
import tempfile
import unittest
from pathlib import Path

class DemoTest(unittest.TestCase):
    def test_simulation_transfers_are_bounded_and_ephemeral(self):
        root = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as work:
            binary = Path(work) / "bank-demo"
            subprocess.run(["cc", "-std=c17", "-Wall", "-Wextra", "-Werror", str(root/"BankAccountCode.c"), "-lcrypto", "-o", str(binary)], check=True)
            commands = "\n".join([
                "1", "alice", "synthetic-alice-passphrase",
                "1", "bob", "synthetic-bob-passphrase",
                "2", "alice", "synthetic-alice-passphrase",
                "2", "bob", "-100",
                "2", "bob", "100001",
                "2", "missing", "100",
                "2", "alice", "100",
                "2", "bob", "100",
                "1", "3",
                "2", "bob", "synthetic-bob-passphrase", "1", "4", ""
            ])
            result = subprocess.run([str(binary)], cwd=work, input=commands, text=True, capture_output=True, timeout=15, check=True)
            self.assertEqual(result.stdout.count("Transfer rejected."), 4)
            self.assertEqual(result.stdout.count("Simulated transfer completed."), 1)
            self.assertIn("Simulated balance: 99900 cents", result.stdout)
            self.assertIn("Simulated balance: 100100 cents", result.stdout)
            self.assertEqual([p.name for p in Path(work).iterdir()], ["bank-demo"])
            attempts = ["1", "test", "synthetic-passphrase"]
            for _ in range(5):
                attempts += ["2", "test", "wrong-passphrase"]
            attempts += ["2", "3", ""]
            result = subprocess.run([str(binary)], cwd=work, input="\n".join(attempts), text=True, capture_output=True, timeout=15, check=True)
            self.assertEqual(result.stdout.count("Invalid credentials."), 5)
            self.assertIn("Demo login paused until restart.", result.stdout)
