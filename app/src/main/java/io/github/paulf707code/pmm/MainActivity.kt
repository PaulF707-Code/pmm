package io.github.paulf707code.pmm

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Button
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import io.github.paulf707code.pmm.ui.theme.PerpetualMotionMusicTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            PerpetualMotionMusicTheme {
                Scaffold(modifier = Modifier.fillMaxSize()) { innerPadding ->
                    NotePad(modifier = Modifier.padding(innerPadding))
                }
            }
        }
    }

    override fun onStart() {
        super.onStart()
//        AudioEngine.start(this)
    }

    override fun onStop() {
//        AudioEngine.stop()
        super.onStop()
    }
}

private val notes = listOf(
    "E1" to 28, "F#1" to 30, "G#1" to 32, "A1" to 33,
    "B1" to 35, "C#2" to 37, "D#2" to 39, "E2" to 40,
)

@Composable
fun NotePad(modifier: Modifier = Modifier) {
    Column(
        modifier = modifier.padding(16.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text("Perpetual Motion Music - Milestone 1: bass sample test")
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.spacedBy(8.dp)
        ) {
            for ((label, note) in notes) {
                Button(
                    onClick = { AudioEngine.noteOn(note) },
                    modifier = Modifier.weight(1f),
                    contentPadding = PaddingValues(0.dp)
                ) {
                    Text(label)
                }
            }
        }
    }
}

@Preview(showBackground = true)
@Composable
fun NotePadPreview() {
    PerpetualMotionMusicTheme {
        NotePad()
    }
}
