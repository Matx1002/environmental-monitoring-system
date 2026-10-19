package io.github.matx1002.envmon.android

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import io.github.matx1002.envmon.android.ui.theme.EnvMonTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            EnvMonTheme {
                EnvMonApp()
            }
        }
    }
}

@Composable
fun EnvMonApp() {
    var accountSelected by rememberSaveable { mutableStateOf(false) }

    Scaffold(
        modifier = Modifier.fillMaxSize(),
        bottomBar = {
            NavigationBar {
                NavigationBarItem(
                    selected = !accountSelected,
                    onClick = { accountSelected = false },
                    icon = {
                        Icon(painterResource(R.drawable.ic_stations), contentDescription = null)
                    },
                    label = { Text(stringResource(R.string.my_stations)) }
                )
                NavigationBarItem(
                    selected = accountSelected,
                    onClick = { accountSelected = true },
                    icon = {
                        Icon(painterResource(R.drawable.ic_account), contentDescription = null)
                    },
                    label = { Text(stringResource(R.string.account)) }
                )
            }
        }
    ) { innerPadding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding)
                .padding(24.dp),
            verticalArrangement = Arrangement.spacedBy(16.dp)
        ) {
            Text(
                text = stringResource(if (accountSelected) R.string.account else R.string.my_stations),
                style = MaterialTheme.typography.headlineMedium
            )
            Text(
                text = stringResource(
                    if (accountSelected) R.string.account_placeholder else R.string.stations_placeholder
                )
            )
        }
    }
}

@Preview(showBackground = true)
@Composable
fun EnvMonAppPreview() {
    EnvMonTheme {
        EnvMonApp()
    }
}
