package com.bernzy;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.content.Intent;
import android.net.Uri;

final class AccessRuntime {
    private AccessRuntime() {}

    static final String LOCAL_KEY = "VINKRA2026";

    static void start(final Context context, final String key) {
        LoginActivity.showProgressBar(true);
        LoginActivity.showNotification(context, "Validando key...", false);

        final String candidate = key == null ? "" : key.trim();
        final boolean approved = LOCAL_KEY.equalsIgnoreCase(candidate);
        if (approved) Floater.approveLoginFromServer();

        ((Activity) context).runOnUiThread(new Runnable() {
            @Override
            public void run() {
                LoginActivity.showProgressBar(false);
                if (approved) {
                    context.getSharedPreferences("BKL_PREFS", Context.MODE_PRIVATE)
                            .edit()
                            .putString("BERNZY_LICENSE_KEY", LOCAL_KEY)
                            .putString("BERNZY_LICENSE_EXPIRES_AT", "never")
                            .apply();
                    LoginActivity.showGameLauncher(context);
                } else {
                    LoginActivity.showNotification(context, "Key inválida.", true);
                }
            }
        });
    }

    private static String messageFor(String reason) {
        if (reason == null) return "Não foi possível validar a key.";
        switch (reason.toLowerCase()) {
            case "invalid_key": return "Key inválida.";
            case "paused": return "Esta key está pausada.";
            case "expired": return "Esta key expirou.";
            case "device_limit": return "Limite de aparelhos atingido.";
            case "device_mismatch": return "Esta key está vinculada a outro aparelho.";
            case "device_banned": return "Este aparelho está bloqueado.";
            case "ip_banned": return "Este IP está bloqueado.";
            case "app_mismatch": return "Esta key não está liberada para este app.";
            case "invalid_expiry": return "A resposta de validade da key é inválida.";
            case "maintenance": return "Servidor em manutenção.";
            default: return "Não foi possível validar a key. Tente novamente.";
        }
    }

    private static void showNotice(Context context,
                                   BernzyLicenseClient.Result result,
                                   String message) {
        AlertDialog.Builder builder = new AlertDialog.Builder(context);
        builder.setTitle(result.title == null || result.title.trim().isEmpty()
                ? "Em manutenção" : result.title);
        builder.setMessage(message == null || message.trim().isEmpty()
                ? "Servidor em manutenção." : message);

        Uri joinUri = null;
        if (result.joinUrl != null && !result.joinUrl.trim().isEmpty()) {
            Uri candidate = Uri.parse(result.joinUrl.trim());
            if ("https".equalsIgnoreCase(candidate.getScheme()) && candidate.getHost() != null) {
                joinUri = candidate;
            }
        }
        if (joinUri != null) {
            final Uri finalJoinUri = joinUri;
            builder.setPositiveButton(
                    result.joinLabel == null || result.joinLabel.trim().isEmpty()
                            ? "Join" : result.joinLabel,
                    new DialogInterface.OnClickListener() {
                        @Override
                        public void onClick(DialogInterface dialog, int which) {
                            context.startActivity(new Intent(Intent.ACTION_VIEW, finalJoinUri));
                        }
                    });
            builder.setNegativeButton("Fechar", null);
        } else {
            builder.setPositiveButton("OK", null);
        }
        builder.show();
    }
}
