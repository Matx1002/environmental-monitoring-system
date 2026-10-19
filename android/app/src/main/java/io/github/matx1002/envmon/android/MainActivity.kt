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
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.painterResource
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import androidx.navigation.NavGraph.Companion.findStartDestination
import androidx.navigation.compose.NavHost
import androidx.navigation.compose.composable
import androidx.navigation.compose.currentBackStackEntryAsState
import androidx.navigation.compose.rememberNavController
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
    val navController = rememberNavController()
    val backStackEntry by navController.currentBackStackEntryAsState()
    val currentRoute = backStackEntry?.destination?.route

    fun navigateTo(route: String) {
        navController.navigate(route) {
            popUpTo(navController.graph.findStartDestination().id) {
                saveState = true
            }
            launchSingleTop = true
            restoreState = true
        }
    }

    Scaffold(
        modifier = Modifier.fillMaxSize(),
        bottomBar = {
            NavigationBar {
                NavigationBarItem(
                    selected = currentRoute == "stations",
                    onClick = { navigateTo("stations") },
                    icon = {
                        Icon(painterResource(R.drawable.ic_stations), contentDescription = null)
                    },
                    label = { Text(stringResource(R.string.my_stations)) }
                )
                NavigationBarItem(
                    selected = currentRoute == "account",
                    onClick = { navigateTo("account") },
                    icon = {
                        Icon(painterResource(R.drawable.ic_account), contentDescription = null)
                    },
                    label = { Text(stringResource(R.string.account)) }
                )
            }
        }
    ) { innerPadding ->
        NavHost(
            navController = navController,
            startDestination = "stations",
            modifier = Modifier
                .fillMaxSize()
                .padding(innerPadding)
        ) {
            composable("stations") {
                PlaceholderScreen(
                    title = stringResource(R.string.my_stations),
                    description = stringResource(R.string.stations_placeholder)
                )
            }
            composable("account") {
                PlaceholderScreen(
                    title = stringResource(R.string.account),
                    description = stringResource(R.string.account_placeholder)
                )
            }
        }
    }
}

@Composable
private fun PlaceholderScreen(title: String, description: String) {
    Column(
        modifier = Modifier.fillMaxSize().padding(24.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(text = title, style = MaterialTheme.typography.headlineMedium)
        Text(text = description)
    }
}

@Preview(showBackground = true)
@Composable
fun EnvMonAppPreview() {
    EnvMonTheme {
        EnvMonApp()
    }
}
