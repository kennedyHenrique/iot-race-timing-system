package com.example.iotracetimingproject.viewmodel

import androidx.lifecycle.ViewModel
import com.example.iotracetimingproject.model.RaceResult
import com.example.iotracetimingproject.repository.RaceRepository
import kotlinx.coroutines.flow.StateFlow

class RaceViewModel : ViewModel() {
    private val repository = RaceRepository()

    val latestRace: StateFlow<RaceResult?> = repository.latestRace
    val errorMessage: StateFlow<String?> = repository.errorMessage

    init {
        repository.observeLatestRace()
    }

    override fun onCleared() {
        repository.stopObserving()
        super.onCleared()
    }
}