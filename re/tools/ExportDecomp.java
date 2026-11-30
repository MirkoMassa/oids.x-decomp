import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.listing.*;
import java.io.*;
public class ExportDecomp extends GhidraScript {
  public void run() throws Exception {
    String out = getScriptArgs()[0];
    DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
    PrintWriter all = new PrintWriter(new FileWriter(out + "/all.c"));
    PrintWriter idx = new PrintWriter(new FileWriter(out + "/index.tsv"));
    for (Function f : currentProgram.getFunctionManager().getFunctions(true)) {
      if (monitor.isCancelled()) break;
      DecompileResults r = d.decompileFunction(f, 60, monitor);
      String c = (r != null && r.decompileCompleted()) ? r.getDecompiledFunction().getC() : "/* decompile failed */\n";
      all.println("// ==== " + f.getName() + " @ " + f.getEntryPoint() + " size=" + f.getBody().getNumAddresses());
      all.println(c);
      idx.println(f.getEntryPoint() + "\t" + f.getName() + "\t" + f.getBody().getNumAddresses() + "\t" + f.isThunk());
    }
    all.close(); idx.close();
  }
}
