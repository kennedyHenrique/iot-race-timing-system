package com.example.iotracetimingproject.model

import androidx.annotation.Keep
import java.util.Locale
import kotlin.math.abs

data class CarStanding(
    val name: String,
    val reactionMs: Long,
    val totalMs: Long,
    val falseStart: Boolean,
    val isDisqualified: Boolean,
    val displayTimeOrGap: String
) {
    val formattedReaction: String
        get() = String.format(Locale.US, "%+.3f s", reactionMs / 1000.0)
}

@Keep
data class RaceResult(
    val device_id: String = "",
    val race_event: String = "",
    val race_status: String = "",
    val carA_reaction_ms: Long = 0L,
    val carA_total_ms: Long = 0L,
    val carA_false_start: Boolean = false,
    val carB_reaction_ms: Long = 0L,
    val carB_total_ms: Long = 0L,
    val carB_false_start: Boolean = false
) {
    fun getStandings(): List<CarStanding> {
        // Caso 1: Ambos queimaram -> Desclassifica quem queimou primeiro (menor valor negativo, ex: -87 < -45)
        if (carA_false_start && carB_false_start) {
            val aBurnedFirst = carA_reaction_ms <= carB_reaction_ms
            val winner = if (aBurnedFirst) {
                CarStanding("Carro B", carB_reaction_ms, carB_total_ms, true, false, "QUEIMOU (2º)")
            } else {
                CarStanding("Carro A", carA_reaction_ms, carA_total_ms, true, false, "QUEIMOU (2º)")
            }
            val loser = if (aBurnedFirst) {
                CarStanding("Carro A", carA_reaction_ms, carA_total_ms, true, true, "DSQ (Queimou 1º)")
            } else {
                CarStanding("Carro B", carB_reaction_ms, carB_total_ms, true, true, "DSQ (Queimou 1º)")
            }
            return listOf(winner, loser)
        }

        // Caso 2: Apenas um queimou -> Infrator é desclassificado
        if (carA_false_start || carB_false_start) {
            val winner = if (carA_false_start) {
                CarStanding(
                    "Carro B",
                    carB_reaction_ms,
                    carB_total_ms,
                    false,
                    false,
                    String.format(Locale.US, "%.3f s", carB_total_ms / 1000.0)
                )
            } else {
                CarStanding(
                    "Carro A",
                    carA_reaction_ms,
                    carA_total_ms,
                    false,
                    false,
                    String.format(Locale.US, "%.3f s", carA_total_ms / 1000.0)
                )
            }
            val loser = if (carA_false_start) {
                CarStanding("Carro A", carA_reaction_ms, carA_total_ms, true, true, "DSQ (Queimou)")
            } else {
                CarStanding("Carro B", carB_reaction_ms, carB_total_ms, true, true, "DSQ (Queimou)")
            }
            return listOf(winner, loser)
        }

        // Caso 3: Largada limpa para ambos -> Ordena pelo menor tempo total + Gap F1
        val gapMs = abs(carA_total_ms - carB_total_ms)
        val gapFormatted = if (gapMs == 0L) {
            "EMPATE (+0.000 s)"
        } else {
            String.format(Locale.US, "+%.3f s", gapMs / 1000.0)
        }

        return if (carA_total_ms <= carB_total_ms) {
            listOf(
                CarStanding(
                    "Carro A",
                    carA_reaction_ms,
                    carA_total_ms,
                    false,
                    false,
                    String.format(Locale.US, "%.3f s", carA_total_ms / 1000.0)
                ),
                CarStanding("Carro B", carB_reaction_ms, carB_total_ms, false, false, gapFormatted)
            )
        } else {
            listOf(
                CarStanding(
                    "Carro B",
                    carB_reaction_ms,
                    carB_total_ms,
                    false,
                    false,
                    String.format(Locale.US, "%.3f s", carB_total_ms / 1000.0)
                ),
                CarStanding("Carro A", carA_reaction_ms, carA_total_ms, false, false, gapFormatted)
            )
        }
    }
}