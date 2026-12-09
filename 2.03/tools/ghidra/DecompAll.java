// DecompAll.java - Ghidra headless script: write the pseudocode of every function to
// OUTDIR/<addr>.c (the decomp/functions format the tools read) and a list of function starts
// with their sizes to OUTDIR/../functions.txt. Used to decompile 2.03 and 2.04.
// Args: OUTDIR
//@category BlastDoors
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;

public class DecompAll extends GhidraScript {
    @Override
    public void run() throws Exception {
        File out = new File(getScriptArgs()[0]);
        out.mkdirs();
        DecompInterface di = new DecompInterface();
        di.openProgram(currentProgram);
        int ok = 0, n = 0;
        try (PrintWriter list = new PrintWriter(new File(out.getParentFile(), "functions.txt"))) {
            for (Function f : currentProgram.getListing().getFunctions(true)) {
                if (f.isExternal() || f.isThunk()) continue;
                n++;
                String name = "0x" + Long.toHexString(f.getEntryPoint().getOffset());
                list.println(name + " " + f.getBody().getNumAddresses() + " " + f.getName());
                DecompileResults r = di.decompileFunction(f, 60, monitor);
                String body = r.decompileCompleted() ? r.getDecompiledFunction().getC()
                                                      : "// decompile failed: " + r.getErrorMessage() + "\n";
                if (r.decompileCompleted()) ok++;
                try (PrintWriter w = new PrintWriter(new File(out, name + ".c"))) {
                    w.println("// ghidra headless (tools/ghidra/DecompAll.java)");
                    w.println("// address: " + name);
                    w.println("// pseudocode: provider-specific; not original source");
                    w.println();
                    w.print(body);
                }
            }
        }
        println("DecompAll: " + ok + " of " + n + " decompiled");
    }
}
