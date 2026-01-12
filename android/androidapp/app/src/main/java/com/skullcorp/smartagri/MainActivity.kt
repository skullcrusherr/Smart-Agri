package com.skullcorp.smartagri

import android.os.Bundle
import android.util.Log
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import com.google.firebase.database.*
import java.text.SimpleDateFormat
import java.util.*

class MainActivity : AppCompatActivity() {

    private lateinit var tvTemp: TextView
    private lateinit var tvHumidity: TextView
    private lateinit var tvLight: TextView
    private lateinit var tvSoil: TextView
    private lateinit var tvPump: TextView
    private lateinit var tvAlarm: TextView
    private lateinit var tvAuto: TextView
    private lateinit var tvTs: TextView

    private lateinit var ref: DatabaseReference
    private var listener: ValueEventListener? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        // Initialize Views
        tvTemp = findViewById(R.id.tvTemp)
        tvHumidity = findViewById(R.id.tvHumidity)
        tvLight = findViewById(R.id.tvLight)
        tvSoil = findViewById(R.id.tvSoil)
        tvPump = findViewById(R.id.tvPump)
        tvAlarm = findViewById(R.id.tvAlarm)
        tvAuto = findViewById(R.id.tvAuto)
        tvTs = findViewById(R.id.tvTs)

        try {
            val database = FirebaseDatabase.getInstance("https://smart-agri-a533f-default-rtdb.asia-southeast1.firebasedatabase.app")
            ref = database.getReference("devices/device1/current")

            listener = object : ValueEventListener {
                override fun onDataChange(snapshot: DataSnapshot) {
                    if (!snapshot.exists()) return
                    
                    try {
                        val temp = snapshot.child("temp").value?.toString()?.toDoubleOrNull()
                        val hum = snapshot.child("humidity").value?.toString()?.toDoubleOrNull()
                        val light = snapshot.child("light").value?.toString()?.toDoubleOrNull()
                        val soil = snapshot.child("soil").value?.toString()?.toLongOrNull()
                        val pump = snapshot.child("pump").value?.toString()?.toLongOrNull()
                        val alarm = snapshot.child("alarm").value?.toString()?.toLongOrNull()
                        val auto = snapshot.child("auto").value?.toString()?.toLongOrNull()
                        val ts = snapshot.child("ts").value?.toString()?.toLongOrNull()

                        tvTemp.text = String.format(Locale.getDefault(), "%.1f°C", temp ?: 0.0)
                        tvHumidity.text = String.format(Locale.getDefault(), "%.1f%%", hum ?: 0.0)
                        tvLight.text = String.format(Locale.getDefault(), "%.0f", light ?: 0.0)
                        tvSoil.text = (soil ?: 0).toString()

                        // Status styling
                        updateStatus(tvPump, pump == 1L, "RUNNING", "IDLE")
                        updateStatus(tvAlarm, alarm == 1L, "ACTIVE", "OFF")
                        updateStatus(tvAuto, auto == 1L, "ENABLED", "DISABLED")

                        // Format Timestamp
                        ts?.let {
                            val sdf = SimpleDateFormat("dd MMM, hh:mm a", Locale.getDefault())
                            tvTs.text = "Last updated: ${sdf.format(Date(it * 1000))}"
                        }
                        
                    } catch (e: Exception) {
                        Log.e("SmartAgri", "Data parsing error", e)
                    }
                }

                override fun onCancelled(error: DatabaseError) {
                    Log.e("SmartAgri", "Database error: ${error.message}")
                }
            }
            ref.addValueEventListener(listener!!)
        } catch (e: Exception) {
            Log.e("SmartAgri", "Firebase Setup Error", e)
        }
    }

    private fun updateStatus(view: TextView, isActive: Boolean, activeText: String, inactiveText: String) {
        view.text = if (isActive) activeText else inactiveText
        val colorRes = if (isActive) R.color.primary else R.color.text_secondary
        view.setTextColor(ContextCompat.getColor(this, colorRes))
    }

    override fun onDestroy() {
        super.onDestroy()
        if (::ref.isInitialized && listener != null) {
            ref.removeEventListener(listener!!)
        }
    }
}
