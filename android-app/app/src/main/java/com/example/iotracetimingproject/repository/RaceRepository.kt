package com.example.iotracetimingproject.repository

import com.example.iotracetimingproject.model.RaceResult
import com.google.firebase.database.DataSnapshot
import com.google.firebase.database.DatabaseError
import com.google.firebase.database.FirebaseDatabase
import com.google.firebase.database.ValueEventListener
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

class RaceRepository {
    // Escuta o nó fixo /latest_race para evitar falhas de ordenação lexicográfica em chaves race_<millis>
    private val latestRaceRef = FirebaseDatabase.getInstance().getReference("latest_race")

    private val _latestRace = MutableStateFlow<RaceResult?>(null)
    val latestRace: StateFlow<RaceResult?> = _latestRace.asStateFlow()

    private val _errorMessage = MutableStateFlow<String?>(null)
    val errorMessage: StateFlow<String?> = _errorMessage.asStateFlow()

    private var activeListener: ValueEventListener? = null

    fun observeLatestRace() {
        if (activeListener != null) return

        val listener = object : ValueEventListener {
            override fun onDataChange(snapshot: DataSnapshot) {
                _errorMessage.value = null
                if (snapshot.exists()) {
                    _latestRace.value = snapshot.getValue(RaceResult::class.java)
                }
            }

            override fun onCancelled(error: DatabaseError) {
                _errorMessage.value = "Erro ao ler do Firebase: ${error.message}"
            }
        }

        activeListener = listener
        latestRaceRef.addValueEventListener(listener)
    }

    fun stopObserving() {
        activeListener?.let {
            latestRaceRef.removeEventListener(it)
            activeListener = null
        }
    }
}