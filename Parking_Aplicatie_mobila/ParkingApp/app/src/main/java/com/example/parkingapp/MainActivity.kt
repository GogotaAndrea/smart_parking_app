package com.example.parkingapp

import android.os.Bundle
import android.widget.Toast
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.compose.foundation.layout.*
import androidx.compose.material3.*
import androidx.compose.runtime.*
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import com.google.gson.JsonParser
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import okhttp3.OkHttpClient
import okhttp3.Request

class MainActivity : ComponentActivity() {

    private val channelId = "3179307"  // ID-ul canalului ThingSpeak
    private val readApiKey = "ZDH3VPS0E72VD3PE"
    private val totalSpots = 20        // total locuri definite în cod

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            ParkingAppUI()
        }
    }

    @Composable
    fun ParkingAppUI() {
        var availableSpots by remember { mutableStateOf("…") }
        val scope = rememberCoroutineScope()

        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(16.dp),
            horizontalAlignment = Alignment.CenterHorizontally,
            verticalArrangement = Arrangement.Center
        ) {

            // Titlu aplicație
            Text(
                text = "Parcare IoTwins",
                fontSize = 32.sp,
                color = MaterialTheme.colorScheme.primary
            )

            Spacer(modifier = Modifier.height(32.dp))

            Text(text = "Available Spots:", fontSize = 24.sp)
            Spacer(modifier = Modifier.height(16.dp))

            Text(
                text = if (availableSpots.startsWith("0")) "Parking Full" else availableSpots,
                fontSize = 48.sp,
                color = MaterialTheme.colorScheme.primary
            )

            Spacer(modifier = Modifier.height(32.dp))

            Button(onClick = {
                scope.launch {
                    val result = fetchAvailableSpots()
                    if (result != null) {
                        availableSpots = result
                    } else {
                        Toast.makeText(
                            this@MainActivity,
                            "Failed to fetch data",
                            Toast.LENGTH_SHORT
                        ).show()
                    }
                }
            }) {
                Text("Refresh")
            }
        }

        // Load initial data
        LaunchedEffect(Unit) {
            val result = fetchAvailableSpots()
            if (result != null) availableSpots = result
        }
    }

    private suspend fun fetchAvailableSpots(): String? {
        return withContext(Dispatchers.IO) {
            try {
                val client = OkHttpClient()
                val url =
                    "https://api.thingspeak.com/channels/$channelId/fields/1.json?api_key=$readApiKey&results=1"

                val request = Request.Builder().url(url).build()
                val response = client.newCall(request).execute()
                val body = response.body?.string()
                println("ThingSpeak response: $body") // debug

                if (body != null) {
                    val json = JsonParser.parseString(body).asJsonObject
                    val feeds = json.getAsJsonArray("feeds")
                    if (feeds.size() > 0) {
                        val latestValue =
                            feeds[feeds.size() - 1].asJsonObject.get("field1")?.asString ?: "0"
                        "$latestValue / $totalSpots"
                    } else "0 / $totalSpots"
                } else null
            } catch (e: Exception) {
                e.printStackTrace()
                null
            }
        }
    }
}
