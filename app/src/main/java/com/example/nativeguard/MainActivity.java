package com.example.nativeguard;

import androidx.appcompat.app.AppCompatActivity;
import android.graphics.Color;
import android.os.Bundle;
import android.widget.Button;
import android.widget.TextView;

public class MainActivity extends AppCompatActivity {

    private NativeGuard guard;
    private TextView tvStatus, tvGreet, tvPower;
    private Button btnRecheck;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        guard     = new NativeGuard();
        tvStatus  = findViewById(R.id.tvStatus);
        tvGreet   = findViewById(R.id.tvGreet);
        tvPower   = findViewById(R.id.tvPower);
        btnRecheck = findViewById(R.id.btnRecheck);

        runSecurityCheck();

        btnRecheck.setOnClickListener(v -> runSecurityCheck());
    }

    private void runSecurityCheck() {
        boolean compromised = guard.checkRuntimeIntegrity();

        if (compromised) {
            tvStatus.setText("Statut : environnement suspect detecte");
            tvStatus.setTextColor(Color.parseColor("#B71C1C"));
            tvGreet.setText("Fonction native desactivee");
            tvPower.setText("Calcul bloque");
        } else {
            tvStatus.setText("Statut : environnement sain");
            tvStatus.setTextColor(Color.parseColor("#1B5E20"));
            tvGreet.setText(guard.greetFromNative());
            long result = guard.computePower(3, 8);
            tvPower.setText("3^8 = " + result);
        }
    }
}