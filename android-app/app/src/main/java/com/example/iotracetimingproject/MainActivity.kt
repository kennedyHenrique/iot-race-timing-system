package com.example.iotracetimingproject

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.viewModels
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.CircularProgressIndicator
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.example.iotracetimingproject.model.CarStanding
import com.example.iotracetimingproject.model.RaceResult
import com.example.iotracetimingproject.ui.theme.IoTRaceTimingProjectTheme
import com.example.iotracetimingproject.viewmodel.RaceViewModel

class MainActivity : ComponentActivity() {

    private val viewModel: RaceViewModel by viewModels()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            IoTRaceTimingProjectTheme {
                Surface(
                    modifier = Modifier.fillMaxSize(),
                    color = MaterialTheme.colorScheme.background
                ) {
                    val raceResult by viewModel.latestRace.collectAsState()
                    val errorMessage by viewModel.errorMessage.collectAsState()
                    RaceDashboard(
                        raceResult = raceResult,
                        errorMessage = errorMessage
                    )
                }
            }
        }
    }
}

@Composable
fun RaceDashboard(
    raceResult: RaceResult?,
    errorMessage: String? = null
) {
    Column(
        modifier = Modifier
            .fillMaxSize()
            .padding(16.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
        verticalArrangement = Arrangement.Center
    ) {
        Text(
            text = "Cronômetro IoT — F1 Drag",
            fontSize = 28.sp,
            fontWeight = FontWeight.Bold,
            color = MaterialTheme.colorScheme.primary
        )

        Spacer(modifier = Modifier.height(24.dp))

        if (errorMessage != null) {
            Text(
                text = errorMessage,
                color = MaterialTheme.colorScheme.error,
                fontSize = 14.sp,
                modifier = Modifier.padding(bottom = 16.dp)
            )
        }

        if (raceResult != null) {
            val standings = raceResult.getStandings()

            Card(
                modifier = Modifier.fillMaxWidth(),
                elevation = CardDefaults.cardElevation(defaultElevation = 8.dp)
            ) {
                Column(
                    modifier = Modifier
                        .fillMaxWidth()
                        .padding(20.dp)
                ) {
                    Row(
                        modifier = Modifier.fillMaxWidth(),
                        horizontalArrangement = Arrangement.SpaceBetween,
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Text(
                            text = "Status: ${raceResult.race_status}",
                            fontSize = 16.sp,
                            fontWeight = FontWeight.SemiBold
                        )
                        if (raceResult.race_event.isNotBlank()) {
                            Text(
                                text = raceResult.race_event,
                                fontSize = 13.sp,
                                color = MaterialTheme.colorScheme.primary,
                                fontWeight = FontWeight.Medium
                            )
                        }
                    }

                    Text(
                        text = "Dispositivo: ${raceResult.device_id}",
                        fontSize = 13.sp,
                        color = MaterialTheme.colorScheme.onSurfaceVariant
                    )

                    Spacer(modifier = Modifier.height(16.dp))
                    HorizontalDivider()
                    Spacer(modifier = Modifier.height(8.dp))

                    standings.forEachIndexed { index, carStanding ->
                        F1TelemetryRow(
                            positionIndex = index,
                            car = carStanding
                        )
                        if (index < standings.lastIndex) {
                            HorizontalDivider(
                                color = MaterialTheme.colorScheme.outlineVariant.copy(alpha = 0.5f)
                            )
                        }
                    }
                }
            }
        } else {
            CircularProgressIndicator()
            Spacer(modifier = Modifier.height(16.dp))
            Text("Aguardando dados do ESP32...", fontSize = 16.sp)
        }
    }
}

@Composable
fun F1TelemetryRow(positionIndex: Int, car: CarStanding) {
    val badgeText = if (car.isDisqualified) "DSQ" else "P${positionIndex + 1}"
    val badgeColor = if (car.isDisqualified) {
        MaterialTheme.colorScheme.error
    } else {
        MaterialTheme.colorScheme.primary
    }

    Row(
        modifier = Modifier
            .fillMaxWidth()
            .padding(vertical = 10.dp),
        horizontalArrangement = Arrangement.SpaceBetween,
        verticalAlignment = Alignment.CenterVertically
    ) {
        Row(verticalAlignment = Alignment.CenterVertically) {
            Text(
                text = badgeText,
                fontWeight = FontWeight.Black,
                fontSize = 20.sp,
                color = badgeColor,
                modifier = Modifier.width(56.dp)
            )
            Column {
                Text(
                    text = car.name,
                    fontWeight = FontWeight.Bold,
                    fontSize = 18.sp
                )
                Text(
                    text = "Reação: ${car.formattedReaction}",
                    fontSize = 13.sp,
                    color = if (car.falseStart) {
                        MaterialTheme.colorScheme.error
                    } else {
                        MaterialTheme.colorScheme.onSurfaceVariant
                    }
                )
            }
        }

        Text(
            text = car.displayTimeOrGap,
            fontWeight = FontWeight.Bold,
            fontSize = 18.sp,
            color = if (car.isDisqualified) {
                MaterialTheme.colorScheme.error
            } else {
                MaterialTheme.colorScheme.onSurface
            }
        )
    }
}

@Preview(showBackground = true)
@Composable
fun RaceDashboardPreview() {
    IoTRaceTimingProjectTheme {
        RaceDashboard(
            raceResult = RaceResult(
                device_id = "esp32c3_gate_01",
                race_event = "drag_2cars",
                race_status = "FINISHED",
                carA_reaction_ms = 185L,
                carA_total_ms = 4320L,
                carA_false_start = false,
                carB_reaction_ms = 240L,
                carB_total_ms = 4512L,
                carB_false_start = false
            )
        )
    }
}