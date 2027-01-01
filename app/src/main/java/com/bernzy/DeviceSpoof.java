package com.bernzy;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.SystemClock;
import android.widget.Toast;

import java.io.BufferedReader;
import java.io.InputStreamReader;

public final class DeviceSpoof {
    private static final String PREFS = "sixth_sense_spoof";
    private static final String PKG = "com.dts.freefireth";
    private static final String ACTIVITY = "com.dts.freefireth/.FFMainActivity";

    private static final String[] PROPS = {
            "ro.product.model",
            "ro.product.manufacturer",
            "ro.product.brand",
            "ro.product.device",
            "ro.product.name",
            "ro.product.board"
    };

    // Perfis divulgados como homologados para 120 FPS no Free Fire.
    private static final String[][] PROFILES = {
            {"Realme 14 5G", "realme", "realme", "Realme 14 5G", "Realme 14 5G", "Realme 14 5G"},
            {"Realme 16 Pro+", "realme", "realme", "Realme 16 Pro+", "Realme 16 Pro+", "Realme 16 Pro+"},
            {"Realme P3 5G", "realme", "realme", "Realme P3 5G", "Realme P3 5G", "Realme P3 5G"},
            {"Realme P4 Pro", "realme", "realme", "Realme P4 Pro", "Realme P4 Pro", "Realme P4 Pro"},
            {"Realme GT 6T", "realme", "realme", "Realme GT 6T", "Realme GT 6T", "Realme GT 6T"},
            {"Realme GT7 Pro", "realme", "realme", "Realme GT7 Pro", "Realme GT7 Pro", "Realme GT7 Pro"},
            {"Infinix GT 30 Pro", "Infinix", "Infinix", "Infinix GT 30 Pro", "Infinix GT 30 Pro", "Infinix GT 30 Pro"},
            {"OnePlus Nord 5", "OnePlus", "OnePlus", "OnePlus Nord 5", "OnePlus Nord 5", "OnePlus Nord 5"}
    };

    private DeviceSpoof() {}

    public static void activate(Context context) {
        SharedPreferences sp = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        if (!sp.getBoolean("saved", false)) {
            for (int i = 0; i < PROPS.length; i++) {
                sp.edit().putString("orig_" + i, getProp(PROPS[i])).apply();
            }
            sp.edit().putBoolean("saved", true).apply();
        }

        int idx = sp.getInt("profile", 0) % PROFILES.length;
        sp.edit().putInt("profile", (idx + 1) % PROFILES.length).apply();

        boolean ok = apply(sp, false, idx);
        Toast.makeText(context, ok
                ? "120 FPS: perfil " + (idx + 1) + "/" + PROFILES.length + " (" + PROFILES[idx][0] + "). Abrindo o jogo..."
                : "Falha ao aplicar spoof. Verifique permissoes root.", Toast.LENGTH_LONG).show();
        if (ok) restartGame();
    }

    public static void restore(Context context) {
        SharedPreferences sp = context.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
        if (!sp.getBoolean("saved", false)) {
            Toast.makeText(context, "Nenhum spoof salvo.", Toast.LENGTH_SHORT).show();
            return;
        }
        boolean ok = apply(sp, true, 0);
        Toast.makeText(context, ok ? "Aparelho restaurado." : "Falha ao restaurar.", Toast.LENGTH_LONG).show();
        if (ok) restartGame();
    }

    private static boolean apply(SharedPreferences sp, boolean restore, int profile) {
        StringBuilder cmd = new StringBuilder();
        cmd.append("RP=$(command -v resetprop);");
        cmd.append("[ -x \"$RP\" ] || RP=/data/adb/ksu/bin/resetprop;");
        cmd.append("[ -x \"$RP\" ] || RP=/data/adb/magisk/resetprop;");
        for (int i = 0; i < PROPS.length; i++) {
            String v = restore ? sp.getString("orig_" + i, "") : PROFILES[profile][i];
            if (v == null || v.isEmpty()) continue;
            cmd.append("$RP '").append(PROPS[i]).append("' '")
                    .append(v.replace("'", "'\\''")).append("';");
        }
        return execSu(cmd.toString());
    }

    private static void restartGame() {
        SystemClock.sleep(900);
        execSu("am force-stop " + PKG + "; am start -n " + ACTIVITY);
    }

    private static boolean execSu(String cmd) {
        Process p = null;
        try {
            p = Runtime.getRuntime().exec(new String[]{"su", "-c", cmd});
            return p.waitFor() == 0;
        } catch (Exception e) {
            return false;
        } finally {
            if (p != null) p.destroy();
        }
    }

    private static String getProp(String key) {
        Process p = null;
        try {
            p = Runtime.getRuntime().exec(new String[]{"getprop", key});
            BufferedReader r = new BufferedReader(new InputStreamReader(p.getInputStream()));
            String line = r.readLine();
            return line == null ? "" : line.trim();
        } catch (Exception e) {
            return "";
        } finally {
            if (p != null) p.destroy();
        }
    }
}
