package io.github.matx1002.envmon.android.ui.screens

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.padding
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.tooling.preview.Preview
import androidx.compose.ui.unit.dp
import io.github.matx1002.envmon.android.R
import io.github.matx1002.envmon.android.ui.theme.EnvMonTheme

@Composable
fun MyStationsScreen(modifier: Modifier = Modifier) {
    Column(
        modifier = modifier.fillMaxSize().padding(24.dp),
        verticalArrangement = Arrangement.spacedBy(16.dp)
    ) {
        Text(
            text = stringResource(R.string.my_stations),
            style = MaterialTheme.typography.headlineMedium
        )
        Text(text = stringResource(R.string.stations_placeholder))
    }
}

@Preview(showBackground = true)
@Composable
private fun MyStationsScreenPreview() {
    EnvMonTheme {
        MyStationsScreen()
    }
}
