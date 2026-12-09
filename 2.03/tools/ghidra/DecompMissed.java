// DecompMissed.java - Ghidra headless script: make functions at the given starts (the ones
// auto-analysis missed) and write their pseudocode to OUTDIR/<addr>.c in the decomp/functions
// format that tools/show.sh and tools/dumprange.sh read.
// Run by tools/decomp_missed.sh. Args: LISTFILE OUTDIR
//@category BlastDoors
import ghidra.app.script.GhidraScript;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import java.io.*;
import java.nio.file.*;
import java.util.*;

public class DecompMissed extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] a = getScriptArgs();
        List<String> lines = Files.readAllLines(Paths.get(a[0]));
        File out = new File(a[1]);
        List<Address> addrs = new ArrayList<>();
        for (String l : lines) {
            l = l.trim();
            if (l.isEmpty() || l.startsWith("#")) continue;
            addrs.add(toAddr(Long.decode(l.split("\s+")[0])));
        }
        Listing listing = currentProgram.getListing();
        for (Address ad : addrs) {
            if (listing.getFunctionAt(ad) != null) continue;
            if (listing.getInstructionAt(ad) == null) disassemble(ad);
            Function inside = listing.getFunctionContaining(ad);
            if (inside != null) {
                // a missed start inside a function Ghidra made too large: cut that one back
                inside.setBody(new AddressSet(inside.getEntryPoint(), ad.previous()));
            }
            new CreateFunctionCmd(ad).applyTo(currentProgram, monitor);
        }
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        int ok = 0;
        for (Address ad : addrs) {
            Function f = listing.getFunctionAt(ad);
            String body;
            if (f == null) {
                body = "// no function could be made here\n";
            } else {
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                body = r.decompileCompleted() ? r.getDecompiledFunction().getC() : "// decompile failed: " + r.getErrorMessage() + "\n";
                if (r.decompileCompleted()) ok++;
            }
            String name = "0x" + Long.toHexString(ad.getOffset());
            try (PrintWriter w = new PrintWriter(new File(out, name + ".c"))) {
                w.println("// ghidra headless (tools/ghidra/DecompMissed.java): a start auto-analysis missed");
                w.println("// address: " + name);
                w.println("// pseudocode: provider-specific; not original source");
                w.println();
                w.print(body);
            }
        }
        println("DecompMissed: " + ok + " of " + addrs.size() + " decompiled");
    }
}
