import agents.robinBaumgarten.Agent;
import engine.core.*;
import java.lang.management.ManagementFactory;
import java.lang.management.ThreadMXBean;
import java.nio.file.*;
import java.util.*;

public class Runner {
    static final int STUCK_TICKS = 1500;
    static final double WALL_SECONDS = 600;

    static class Stop extends RuntimeException {
        final String status;
        Stop(String status) { super(status); this.status = status; }
    }

    static class GuardedAgent implements MarioAgent {
        final Agent inner = new Agent();
        float furthest = -1;
        int ticks = 0, lastProgress = 0;
        final long started = System.nanoTime();

        public void initialize(MarioForwardModel model, MarioTimer timer) { inner.initialize(model, timer); }

        public boolean[] getActions(MarioForwardModel model, MarioTimer timer) {
            float x = model.getMarioFloatPos()[0];
            ticks++;
            if (x > furthest + 1e-3f) { furthest = x; lastProgress = ticks; }
            if (ticks - lastProgress >= STUCK_TICKS) throw new Stop("STUCK");
            if ((System.nanoTime() - started) / 1e9 > WALL_SECONDS) throw new Stop("WALLKILL");
            return inner.getActions(model, timer);
        }

        public String getAgentName() { return "guarded-astar"; }
    }

    static int exitColumn(String level) {
        int column = 0;
        for (String row : level.split("\n")) if (row.indexOf('F') >= 0) column = row.indexOf('F');
        return column;
    }

    public static void main(String[] args) throws Exception {
        String name = args[0];
        List<String> manifest = Files.readAllLines(Paths.get(args[1]));
        int timer = Integer.parseInt(args[2]);
        ThreadMXBean threads = ManagementFactory.getThreadMXBean();
        try (java.io.PrintWriter out = new java.io.PrintWriter(new java.io.FileWriter(args[3], true))) {
            for (String line : manifest) {
                String[] field = line.split("\t", -1);
                String level = new String(Files.readAllBytes(Paths.get(field[2])));
                long cpuStart = threads.getCurrentThreadCpuTime();
                GuardedAgent agent = new GuardedAgent();
                String status;
                double completion;
                try {
                    MarioResult result = new MarioGame().runGame(agent, level, timer, 0, false);
                    status = result.getGameStatus().toString();
                    completion = result.getCompletionPercentage();
                } catch (Stop stop) {
                    status = stop.status;
                    completion = Math.min(1.0, agent.furthest / (exitColumn(level) * 16f));
                }
                double cpu = (threads.getCurrentThreadCpuTime() - cpuStart) / 1e9;
                out.printf(Locale.US, "{\"file\": \"%s\", \"i\": %s, \"flag\": %s, \"win\": %d, \"status\": \"%s\", "
                        + "\"completion\": %.4f, \"cpu_s\": %.2f}%n",
                        name, field[0], field[1], status.equals("WIN") ? 1 : 0, status, completion, cpu);
                out.flush();
            }
        }
    }
}
